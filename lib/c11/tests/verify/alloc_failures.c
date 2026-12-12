/* SPDX-License-Identifier: Apache-2.0 */
/* Exhaustive allocation-failure injection. For one RPC of the generated fixture
 * service the server side and the client side are run once per allocation they
 * make, with exactly that allocation failing. Every run must end in a clean
 * error: THRIFT_NOMEM, or on the server THRIFT_OK when the failure happened
 * inside the handler and was answered with an application exception. Linked
 * with --wrap for malloc/calloc/realloc; build with THRIFT_C11_SANITIZERS=ON so
 * leaks, double frees and use-after-free on the error paths are detected. */
#include "verify_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *pointer, size_t size);
static unsigned long allocation_count, failing_allocation; /* 0 disables injection */

static bool inject(void)
{
    return ++allocation_count == failing_allocation;
}
void *__wrap_malloc(size_t size) { return inject() ? NULL : __real_malloc(size); }
void *__wrap_calloc(size_t count, size_t size) { return inject() ? NULL : __real_calloc(count, size); }
void *__wrap_realloc(void *pointer, size_t size) { return inject() ? NULL : __real_realloc(pointer, size); }

enum { SERVER = 0, CLIENT = 1, SIDES = 2, REQUEST_SEQUENCE = 3 };
struct scenario {
    enum thrift_protocol_kind kind;
    bool multiplexed, framed;
    uint8_t request[VERIFY_WIRE_SIZE], reply[VERIFY_WIRE_SIZE];
    size_t request_size, reply_size;
};
static uint8_t scratch[VERIFY_WIRE_SIZE];

static enum thrift_status open_protocol(const struct scenario *scenario, struct verify_pipe *pipe,
    uint8_t *input, size_t input_size, bool client, struct thrift_framed **framed, struct thrift_protocol *protocol)
{
    struct thrift_transport transport;
    enum thrift_status status = verify_pipe_init(pipe, input, input_size, scratch, sizeof(scratch), &transport);
    if (status == THRIFT_OK && scenario->framed)
        status = thrift_framed_create(transport, VERIFY_FRAME_LIMIT, framed, &transport);
    if (status != THRIFT_OK)
        return status;
    if (client && scenario->multiplexed)
        return thrift_multiplexed_protocol_init(protocol, transport, scenario->kind, verify_service);
    return thrift_protocol_init_kind(protocol, transport, scenario->kind);
}

/* Process the prepared request; keeps the reply of an uninjected run. */
static enum thrift_status run_server(struct scenario *scenario)
{
    struct test_echo_handler handler = VERIFY_HANDLER;
    struct verify_pipe pipe;
    struct thrift_framed *framed = NULL;
    struct thrift_protocol protocol;
    enum thrift_status status = open_protocol(scenario, &pipe, scenario->request, scenario->request_size,
                                              false, &framed, &protocol);
    if (status == THRIFT_OK && scenario->multiplexed) {
        struct thrift_service service = test_echo_service(&handler);
        service.name = verify_service;
        status = thrift_multiplexed_process(&protocol, &service, 1, NULL);
    } else if (status == THRIFT_OK) {
        status = test_echo_process(&protocol, &handler);
    }
    if (status == THRIFT_OK && !failing_allocation) {
        memcpy(scenario->reply, scratch, pipe.output.size);
        scenario->reply_size = pipe.output.size;
    }
    thrift_framed_destroy(framed);
    return status;
}

/* Send the echo call and read the prepared reply; keeps the request bytes. */
static enum thrift_status run_client(struct scenario *scenario)
{
    struct verify_pipe pipe;
    struct thrift_framed *framed = NULL;
    struct thrift_protocol protocol;
    struct test_echo_echo_args args = {0};
    struct test_echo_echo_result result = {0};
    enum thrift_status status = open_protocol(scenario, &pipe, scenario->reply, scenario->reply_size,
                                              true, &framed, &protocol);
    if (status == THRIFT_OK)
        status = test_const_sample_get(&args.f_packet);
    if (status == THRIFT_OK) {
        args.has_packet = true;
        status = test_echo_echo_call(&protocol, REQUEST_SEQUENCE, &args, &result);
    }
    if (status == THRIFT_OK && !result.has_success)
        status = THRIFT_MISSING_RESULT;
    if (!scenario->request_size && pipe.output.size) { /* first run: reply still empty */
        memcpy(scenario->request, scratch, pipe.output.size);
        scenario->request_size = pipe.output.size;
    }
    test_const_sample_clear(&args.f_packet);
    test_echo_echo_result_clear(&result);
    thrift_framed_destroy(framed);
    return status;
}

static int check_scenario(struct scenario *scenario, unsigned long *injected)
{
    int side;
    /* Without a reply the first client run fails after writing the request. */
    (void)run_client(scenario);
    if (!scenario->request_size || run_server(scenario) != THRIFT_OK || run_client(scenario) != THRIFT_OK) {
        fprintf(stderr, "baseline RPC failed\n");
        return EXIT_FAILURE;
    }
    for (side = SERVER; side < SIDES; ++side) {
        unsigned long total, number;
        allocation_count = 0;
        if ((side == SERVER ? run_server(scenario) : run_client(scenario)) != THRIFT_OK)
            return EXIT_FAILURE;
        total = allocation_count;
        if (!total)
            return EXIT_FAILURE;
        for (number = 1; number <= total; ++number) {
            enum thrift_status status;
            allocation_count = 0;
            failing_allocation = number;
            status = side == SERVER ? run_server(scenario) : run_client(scenario);
            failing_allocation = 0;
            ++*injected;
            if (status != THRIFT_NOMEM && !(side == SERVER && status == THRIFT_OK)) {
                fprintf(stderr, "kind=%d multiplexed=%d framed=%d side=%d: failing allocation %lu of %lu gave \"%s\"\n",
                        (int)scenario->kind, (int)scenario->multiplexed, (int)scenario->framed, side,
                        number, total, thrift_status_string(status));
                return EXIT_FAILURE;
            }
        }
    }
    return EXIT_SUCCESS;
}

int main(void)
{
    static struct scenario scenario;
    unsigned long injected = 0;
    int kind, multiplexed, framed;
    if (thrift_log_configure(THRIFT_LOG_FATAL, verify_quiet, NULL) != THRIFT_OK)
        return EXIT_FAILURE;
    for (kind = THRIFT_BINARY; kind <= THRIFT_COMPACT; ++kind)
        for (multiplexed = 0; multiplexed < 2; ++multiplexed)
            for (framed = 0; framed < 2; ++framed) {
                memset(&scenario, 0, sizeof(scenario));
                scenario.kind = (enum thrift_protocol_kind)kind;
                scenario.multiplexed = multiplexed != 0;
                scenario.framed = framed != 0;
                if (check_scenario(&scenario, &injected) != EXIT_SUCCESS)
                    return EXIT_FAILURE;
            }
    return printf("%lu injected allocation failures handled\n", injected) > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
