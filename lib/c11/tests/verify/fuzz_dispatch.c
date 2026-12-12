/* SPDX-License-Identifier: Apache-2.0 */
/* Deterministic mutation fuzzer for the server dispatch path. Valid requests of
 * the generated fixture service (Binary/Compact, plain/multiplexed) are mutated
 * and processed, partly inside frames with forged lengths. The process must
 * never crash; build with THRIFT_C11_SANITIZERS=ON to detect memory errors.
 *   fuzz_dispatch [ITERATIONS] */
#include "verify_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SEED_LIMIT = 16, DEFAULT_ITERATIONS = 200000, MAX_MUTATIONS = 4, MUTATION_KINDS = 7,
       MAX_SPLICE = 8, FRAMED_RATIO = 4, FORGED_LENGTH_RATIO = 8, MULTIPLEXED_RATIO = 16,
       STATUS_SLOTS = THRIFT_STATUS_COUNT + 1, CALL_KINDS = 3, DECIMAL_BASE = 10, FRAME_HEADER = 4 };
static uint8_t seeds[SEED_LIMIT][VERIFY_WIRE_SIZE];
static size_t seed_sizes[SEED_LIMIT], seed_count;
static enum thrift_protocol_kind seed_kinds[SEED_LIMIT];
static bool seed_multiplexed[SEED_LIMIT];
static uint64_t random_state = UINT64_C(0x9e3779b97f4a7c15);

static uint64_t next_random(void) /* xorshift64: fixed seed, reproducible runs */
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 7;
    random_state ^= random_state << 17;
    return random_state;
}

/* Let the generated client write a request; its reply read fails on purpose. */
static int add_seed(enum thrift_protocol_kind kind, bool multiplexed, int call)
{
    static uint8_t unused[VERIFY_WIRE_SIZE];
    struct verify_pipe pipe;
    struct thrift_transport transport;
    struct thrift_protocol protocol;
    enum thrift_status status = verify_pipe_init(&pipe, unused, 0, seeds[seed_count], VERIFY_WIRE_SIZE, &transport);
    if (status == THRIFT_OK)
        status = multiplexed ? thrift_multiplexed_protocol_init(&protocol, transport, kind, verify_service)
                             : thrift_protocol_init_kind(&protocol, transport, kind);
    if (status != THRIFT_OK)
        return EXIT_FAILURE;
    if (call == 0) {
        struct test_echo_echo_args args = {0};
        struct test_echo_echo_result result = {0};
        if (test_const_sample_get(&args.f_packet) != THRIFT_OK)
            return EXIT_FAILURE;
        args.has_packet = true;
        (void)test_echo_echo_call(&protocol, 3, &args, &result);
        test_const_sample_clear(&args.f_packet);
        test_echo_echo_result_clear(&result);
    } else if (call == 1) {
        struct test_base_inherited_args args = {42, true};
        struct test_base_inherited_result result = {0};
        (void)test_echo_inherited_call(&protocol, 4, &args, &result);
    } else {
        struct test_echo_notify_args args = {7, true};
        (void)test_echo_notify_call(&protocol, 5, &args, NULL);
    }
    if (!pipe.output.size)
        return EXIT_FAILURE;
    seed_sizes[seed_count] = pipe.output.size;
    seed_kinds[seed_count] = kind;
    seed_multiplexed[seed_count] = multiplexed;
    ++seed_count;
    return EXIT_SUCCESS;
}

static size_t mutate(uint8_t *data, size_t size)
{
    static const uint8_t interesting[] = {0, 1, 2, 0x7f, 0x80, 0xff, 0x0c, 0x0d, 0x0f, 0x8c, 0xf0, 0xfc};
    size_t mutation, count = 1 + next_random() % MAX_MUTATIONS;
    for (mutation = 0; mutation < count && size; ++mutation) {
        size_t at = next_random() % size, length = 1 + next_random() % MAX_SPLICE, index;
        switch (next_random() % MUTATION_KINDS) {
        case 0: data[at] ^= (uint8_t)(1u << (next_random() % 8)); break;
        case 1: data[at] = (uint8_t)next_random(); break;
        case 2: data[at] = interesting[next_random() % sizeof(interesting)]; break;
        case 3: size = at; break; /* truncate */
        case 4: /* insert random bytes */
            if (size + length < VERIFY_WIRE_SIZE - FRAME_HEADER) {
                memmove(data + at + length, data + at, size - at);
                for (index = 0; index < length; ++index)
                    data[at + index] = (uint8_t)next_random();
                size += length;
            }
            break;
        case 5: /* delete bytes */
            if (at + length < size) {
                memmove(data + at, data + at + length, size - at - length);
                size -= length;
            }
            break;
        default: /* saturate a run, as for huge lengths and counts */
            for (index = 0; index < length && at + index < size; ++index)
                data[at + index] = 0xff;
            break;
        }
    }
    return size;
}

int main(int argc, char **argv)
{
    static uint8_t input[VERIFY_WIRE_SIZE], output[4 * VERIFY_WIRE_SIZE];
    struct test_echo_handler handler = VERIFY_HANDLER;
    unsigned long iterations = DEFAULT_ITERATIONS, iteration, statuses[STATUS_SLOTS] = {0};
    int kind, multiplexed, call;
    size_t index;
    if (argc > 1)
        iterations = strtoul(argv[1], NULL, DECIMAL_BASE);
    if (thrift_log_configure(THRIFT_LOG_FATAL, verify_quiet, NULL) != THRIFT_OK)
        return EXIT_FAILURE;
    for (kind = THRIFT_BINARY; kind <= THRIFT_COMPACT; ++kind)
        for (multiplexed = 0; multiplexed < 2; ++multiplexed)
            for (call = 0; call < CALL_KINDS; ++call)
                if (add_seed((enum thrift_protocol_kind)kind, multiplexed != 0, call) != EXIT_SUCCESS)
                    return EXIT_FAILURE;
    for (iteration = 0; iteration < iterations; ++iteration) {
        size_t seed = next_random() % seed_count, size;
        struct verify_pipe pipe;
        struct thrift_transport transport;
        struct thrift_protocol protocol;
        struct thrift_framed *framed = NULL;
        bool use_frame = next_random() % FRAMED_RATIO == 0;
        enum thrift_status status;
        memcpy(input, seeds[seed], seed_sizes[seed]);
        size = mutate(input, seed_sizes[seed]);
        if (use_frame) { /* frame header, sometimes lying about the length */
            uint32_t length = next_random() % FORGED_LENGTH_RATIO ? (uint32_t)size : (uint32_t)next_random();
            memmove(input + FRAME_HEADER, input, size);
            input[0] = (uint8_t)(length >> 24); input[1] = (uint8_t)(length >> 16);
            input[2] = (uint8_t)(length >> 8); input[3] = (uint8_t)length;
            size += FRAME_HEADER;
        }
        if (verify_pipe_init(&pipe, input, size, output, sizeof(output), &transport) != THRIFT_OK ||
            (use_frame && thrift_framed_create(transport, VERIFY_FRAME_LIMIT, &framed, &transport) != THRIFT_OK) ||
            thrift_protocol_init_kind(&protocol, transport, seed_kinds[seed]) != THRIFT_OK)
            return EXIT_FAILURE;
        if (seed_multiplexed[seed] || next_random() % MULTIPLEXED_RATIO == 0) {
            struct thrift_service service = test_echo_service(&handler);
            service.name = verify_service;
            status = thrift_multiplexed_process(&protocol, &service, 1, next_random() % 2 ? verify_service : NULL);
        } else {
            status = test_echo_process(&protocol, &handler);
        }
        thrift_framed_destroy(framed);
        ++statuses[(unsigned)status < THRIFT_STATUS_COUNT ? (unsigned)status : THRIFT_STATUS_COUNT];
    }
    for (index = 0; index < STATUS_SLOTS; ++index)
        if (statuses[index] && printf("%-40s %lu\n", thrift_status_string((enum thrift_status)index), statuses[index]) < 0)
            return EXIT_FAILURE;
    /* Mutations must both be accepted and be rejected; otherwise the harness is broken. */
    return statuses[THRIFT_OK] && statuses[THRIFT_OK] < iterations && !statuses[THRIFT_STATUS_COUNT] ?
        EXIT_SUCCESS : EXIT_FAILURE;
}
