/* SPDX-License-Identifier: Apache-2.0 */
/* Shared pieces of the verification harnesses: quiet logging, handlers of the
 * generated fixture service and a transport that reads one memory buffer and
 * writes another. */
#ifndef THRIFT_VERIFY_COMMON_H
#define THRIFT_VERIFY_COMMON_H
#include "fixture_types.h"
#include <thrift/c11/processor/thrift_multiplexed_processor.h>
#include <thrift/c11/protocol/thrift_multiplexed_protocol.h>
#include <thrift/c11/transport/thrift_framed_transport.h>
#include <thrift/c11/transport/thrift_memory_buffer.h>
#include <thrift/c11/thrift_log.h>

enum { VERIFY_WIRE_SIZE = 1 << 16, VERIFY_FRAME_LIMIT = 1 << 20 };
static const char verify_service[] = "Echo";

static enum thrift_status verify_quiet(void *context, const struct thrift_log_event *event)
{
    (void)context; (void)event;
    return THRIFT_OK;
}
static enum thrift_status verify_inherited(void *user, const struct test_base_inherited_args *args,
    struct test_base_inherited_result *result)
{
    (void)user;
    result->f_success = args->f_value;
    result->has_success = true;
    return THRIFT_OK;
}
static enum thrift_status verify_echo(void *user, const struct test_echo_echo_args *args,
    struct test_echo_echo_result *result)
{
    (void)user; (void)args;
    result->has_success = true;
    return test_const_sample_get(&result->f_success);
}
static enum thrift_status verify_ping(void *user, const struct test_echo_ping_args *args,
    struct test_echo_ping_result *result)
{
    (void)user; (void)args; (void)result;
    return THRIFT_OK;
}
static enum thrift_status verify_notify(void *user, const struct test_echo_notify_args *args,
    struct test_echo_notify_result *result)
{
    (void)user; (void)args; (void)result;
    return THRIFT_OK;
}
#define VERIFY_HANDLER {NULL, verify_inherited, verify_echo, verify_ping, verify_notify}

struct verify_pipe {
    struct thrift_memory input, output;
    struct thrift_transport reader, writer;
};
static enum thrift_status verify_pipe_read(void *context, void *data, size_t size)
{
    struct verify_pipe *pipe = context;
    return pipe->reader.read(pipe->reader.context, data, size);
}
static enum thrift_status verify_pipe_write(void *context, const void *data, size_t size)
{
    struct verify_pipe *pipe = context;
    return pipe->writer.write(pipe->writer.context, data, size);
}
/* Reads the first input_size bytes of input; writes into output from its start. */
static enum thrift_status verify_pipe_init(struct verify_pipe *pipe, uint8_t *input, size_t input_size,
    uint8_t *output, size_t output_capacity, struct thrift_transport *transport)
{
    enum thrift_status status = thrift_memory_init(&pipe->input, input, VERIFY_WIRE_SIZE, input_size, &pipe->reader);
    if (status == THRIFT_OK)
        status = thrift_memory_init(&pipe->output, output, output_capacity, 0, &pipe->writer);
    transport->context = pipe;
    transport->read = verify_pipe_read;
    transport->write = verify_pipe_write;
    transport->flush = NULL;
    return status;
}
#endif
