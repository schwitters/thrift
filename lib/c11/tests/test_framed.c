/* SPDX-License-Identifier: Apache-2.0 */
#include <thrift/c11/transport/thrift_framed_transport.h>
#include <thrift/c11/transport/thrift_memory_buffer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return EXIT_FAILURE; } } while (0)
enum { WIRE_SIZE = 4096, FRAME_LIMIT = 64, HEADER_SIZE = 4, EMPTY_FRAME_LIMIT = 64,
       SPLIT_OFFSET = 3, PATTERN_SIZE = FRAME_LIMIT };
static const uint8_t first_frame[] = {0, 0, 0, 5, 'h', 'e', 'l', 'l', 'o'};
static const uint8_t second_frame[] = {0, 0, 0, 2, '!', '?'};

/* Counts underlying flushes around a memory transport. */
struct counting {
    struct thrift_transport memory;
    unsigned flushes;
};
static enum thrift_status counting_read(void *context, void *data, size_t size)
{
    struct counting *counting = context;
    return counting->memory.read(counting->memory.context, data, size);
}
static enum thrift_status counting_write(void *context, const void *data, size_t size)
{
    struct counting *counting = context;
    return counting->memory.write(counting->memory.context, data, size);
}
static enum thrift_status counting_flush(void *context)
{
    struct counting *counting = context;
    ++counting->flushes;
    return THRIFT_OK;
}

static int write_frames(void)
{
    uint8_t wire[WIRE_SIZE];
    struct thrift_memory memory;
    struct counting counting = {{0}, 0};
    struct thrift_transport underlying = {&counting, counting_read, counting_write, counting_flush};
    struct thrift_transport transport;
    struct thrift_framed *framed = NULL;
    CHECK(thrift_memory_init(&memory, wire, sizeof(wire), 0, &counting.memory) == THRIFT_OK);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    /* Payload written in pieces is buffered until flush and sent as one frame. */
    CHECK(transport.write(transport.context, "hel", SPLIT_OFFSET) == THRIFT_OK);
    CHECK(transport.write(transport.context, NULL, 0) == THRIFT_OK);
    CHECK(transport.write(transport.context, "lo", 2) == THRIFT_OK);
    CHECK(memory.size == 0);
    CHECK(transport.flush(transport.context) == THRIFT_OK);
    CHECK(counting.flushes == 1);
    CHECK(memory.size == sizeof(first_frame));
    CHECK(!memcmp(wire, first_frame, sizeof(first_frame)));
    /* An empty flush writes no frame but still flushes the underlying transport. */
    CHECK(transport.flush(transport.context) == THRIFT_OK);
    CHECK(counting.flushes == 2);
    CHECK(memory.size == sizeof(first_frame));
    CHECK(transport.write(transport.context, "!?", 2) == THRIFT_OK);
    CHECK(transport.flush(transport.context) == THRIFT_OK);
    CHECK(memory.size == sizeof(first_frame) + sizeof(second_frame));
    CHECK(!memcmp(wire + sizeof(first_frame), second_frame, sizeof(second_frame)));
    thrift_framed_destroy(framed);
    return EXIT_SUCCESS;
}

static int read_frames(void)
{
    uint8_t wire[WIRE_SIZE], decoded[FRAME_LIMIT];
    struct thrift_memory memory;
    struct thrift_transport underlying, transport;
    struct thrift_framed *framed = NULL;
    size_t size = 0;
    memcpy(wire, first_frame, sizeof(first_frame));
    size += sizeof(first_frame);
    memset(wire + size, 0, HEADER_SIZE); /* Empty frames are skipped. */
    size += HEADER_SIZE;
    memcpy(wire + size, second_frame, sizeof(second_frame));
    size += sizeof(second_frame);
    CHECK(thrift_memory_init(&memory, wire, sizeof(wire), size, &underlying) == THRIFT_OK);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, 2) == THRIFT_OK);
    /* Reading never consumes beyond the current frame. */
    CHECK(memory.position == sizeof(first_frame));
    CHECK(transport.read(transport.context, decoded + 2, SPLIT_OFFSET) == THRIFT_OK);
    CHECK(memory.position == sizeof(first_frame));
    CHECK(!memcmp(decoded, "hello", sizeof(first_frame) - HEADER_SIZE));
    CHECK(transport.read(transport.context, decoded, 2) == THRIFT_OK);
    CHECK(!memcmp(decoded, "!?", 2));
    CHECK(memory.position == size);
    CHECK(transport.read(transport.context, decoded, 1) == THRIFT_EOF);
    CHECK(transport.read(transport.context, decoded, 0) == THRIFT_EOF); /* Sticky. */
    thrift_framed_destroy(framed);
    /* One read may span frame boundaries. */
    memory.position = 0;
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, sizeof(first_frame) + sizeof(second_frame) - 2 * HEADER_SIZE) == THRIFT_OK);
    CHECK(!memcmp(decoded, "hello!?", sizeof(first_frame) + sizeof(second_frame) - 2 * HEADER_SIZE));
    thrift_framed_destroy(framed);
    /* Every truncation of a frame fails without exposing partial data. */
    for (size = 0; size < sizeof(first_frame); ++size) {
        memory.size = size;
        memory.position = 0;
        CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
        CHECK(transport.read(transport.context, decoded, 1) == THRIFT_EOF);
        thrift_framed_destroy(framed);
    }
    return EXIT_SUCCESS;
}

static int hostile_frames(void)
{
    static const uint8_t negative[] = {0x80, 0x01, 0x00, 0x01};
    static const uint8_t oversized[] = {0, 0, 0, FRAME_LIMIT + 1};
    uint8_t wire[WIRE_SIZE], decoded[PATTERN_SIZE + 1];
    struct thrift_memory memory;
    struct thrift_transport underlying, transport;
    struct thrift_framed *framed = NULL;
    size_t index;
    /* An unframed versioned Binary message reads as a negative length. */
    memcpy(wire, negative, sizeof(negative));
    CHECK(thrift_memory_init(&memory, wire, sizeof(wire), sizeof(negative), &underlying) == THRIFT_OK);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, 1) == THRIFT_PROTOCOL);
    CHECK(transport.flush(transport.context) == THRIFT_PROTOCOL);
    thrift_framed_destroy(framed);
    memcpy(wire, oversized, sizeof(oversized));
    memory.size = sizeof(oversized);
    memory.position = 0;
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, 1) == THRIFT_LIMIT);
    thrift_framed_destroy(framed);
    /* Endless empty frames are bounded. */
    memset(wire, 0, (EMPTY_FRAME_LIMIT + 1) * HEADER_SIZE);
    memory.size = (EMPTY_FRAME_LIMIT + 1) * HEADER_SIZE;
    memory.position = 0;
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, 1) == THRIFT_LIMIT);
    thrift_framed_destroy(framed);
    /* Writes beyond the frame bound fail and stay failed. */
    memory.size = memory.position = 0;
    for (index = 0; index < sizeof(decoded); ++index)
        decoded[index] = (uint8_t)index;
    CHECK(thrift_framed_create(underlying, PATTERN_SIZE, &framed, &transport) == THRIFT_OK);
    CHECK(transport.write(transport.context, decoded, PATTERN_SIZE) == THRIFT_OK);
    CHECK(transport.write(transport.context, decoded, 1) == THRIFT_LIMIT);
    CHECK(transport.flush(transport.context) == THRIFT_LIMIT);
    CHECK(memory.size == 0);
    thrift_framed_destroy(framed);
    /* The exact bound is accepted in both directions. */
    CHECK(thrift_framed_create(underlying, PATTERN_SIZE, &framed, &transport) == THRIFT_OK);
    CHECK(transport.write(transport.context, decoded, PATTERN_SIZE) == THRIFT_OK);
    CHECK(transport.flush(transport.context) == THRIFT_OK);
    CHECK(memory.size == HEADER_SIZE + PATTERN_SIZE);
    memset(decoded, 0, sizeof(decoded));
    CHECK(transport.read(transport.context, decoded, PATTERN_SIZE) == THRIFT_OK);
    for (index = 0; index < PATTERN_SIZE; ++index)
        CHECK(decoded[index] == (uint8_t)index);
    thrift_framed_destroy(framed);
    return EXIT_SUCCESS;
}

/* One frame carries one message: trailing bytes are rejected, not reinterpreted. */
static int trailing_data(void)
{
    uint8_t wire[WIRE_SIZE], decoded[FRAME_LIMIT];
    struct thrift_memory memory;
    struct thrift_transport underlying, transport;
    struct thrift_framed *framed = NULL;
    memcpy(wire, first_frame, sizeof(first_frame));
    CHECK(thrift_memory_init(&memory, wire, sizeof(wire), sizeof(first_frame), &underlying) == THRIFT_OK);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(thrift_framed_unread(framed) == 0 && thrift_framed_unread(NULL) == 0);
    CHECK(transport.read(transport.context, decoded, SPLIT_OFFSET) == THRIFT_OK);
    CHECK(thrift_framed_unread(framed) == sizeof(first_frame) - HEADER_SIZE - SPLIT_OFFSET);
    /* Replying (or sending the next request) with unread input fails and sends nothing. */
    CHECK(transport.write(transport.context, "x", 1) == THRIFT_OK);
    CHECK(transport.flush(transport.context) == THRIFT_PROTOCOL);
    CHECK(memory.size == sizeof(first_frame));
    CHECK(transport.read(transport.context, decoded, 1) == THRIFT_PROTOCOL); /* Sticky. */
    thrift_framed_destroy(framed);
    /* A fully consumed frame flushes normally. */
    memory.position = 0;
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, decoded, sizeof(first_frame) - HEADER_SIZE) == THRIFT_OK);
    CHECK(thrift_framed_unread(framed) == 0);
    CHECK(transport.flush(transport.context) == THRIFT_OK);
    thrift_framed_destroy(framed);
    return EXIT_SUCCESS;
}

static int invalid_arguments(void)
{
    uint8_t wire[HEADER_SIZE];
    struct thrift_memory memory;
    struct thrift_transport underlying, transport = {0}, missing;
    struct thrift_framed *framed = (struct thrift_framed *)&memory;
    CHECK(thrift_memory_init(&memory, wire, sizeof(wire), 0, &underlying) == THRIFT_OK);
    CHECK(thrift_framed_create(underlying, 0, &framed, &transport) == THRIFT_INVALID);
    CHECK(framed == NULL);
    CHECK(thrift_framed_create(underlying, (size_t)THRIFT_FRAMED_MAX_FRAME_SIZE + 1, &framed, &transport) == THRIFT_INVALID);
    missing = underlying;
    missing.read = NULL;
    CHECK(thrift_framed_create(missing, FRAME_LIMIT, &framed, &transport) == THRIFT_INVALID);
    missing = underlying;
    missing.write = NULL;
    CHECK(thrift_framed_create(missing, FRAME_LIMIT, &framed, &transport) == THRIFT_INVALID);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, NULL, &transport) == THRIFT_INVALID);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, NULL) == THRIFT_INVALID);
    CHECK(transport.read == NULL);
    CHECK(thrift_framed_create(underlying, FRAME_LIMIT, &framed, &transport) == THRIFT_OK);
    CHECK(transport.read(transport.context, NULL, 1) == THRIFT_INVALID);
    CHECK(transport.write(transport.context, NULL, 1) == THRIFT_INVALID);
    CHECK(transport.read(NULL, wire, 1) == THRIFT_INVALID);
    CHECK(transport.flush(NULL) == THRIFT_INVALID);
    thrift_framed_destroy(framed);
    thrift_framed_destroy(NULL);
    return EXIT_SUCCESS;
}

int main(void)
{
    if (write_frames() || read_frames() || hostile_frames() || trailing_data() || invalid_arguments())
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
