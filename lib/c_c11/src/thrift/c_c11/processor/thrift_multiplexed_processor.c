/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements. See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership. The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License. You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied. See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#define _POSIX_C_SOURCE 200809L

#include "thrift/c_c11/processor/thrift_multiplexed_processor.h"

#include <stdlib.h>
#include <string.h>

#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_stored_message.h"

#define STOR_SELF ((thrift_multiplexed_processor_t *)self)

#define SEPARATOR ":"
#define SEPARATOR_LEN 1

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int mux_process(void *self,
                       thrift_protocol_t *in,
                       thrift_protocol_t *out,
                       void *connection_context);
static void mux_free(void *self);

static const thrift_processor_vtable_t mux_vtable = {
    .process = mux_process,
    .free    = mux_free,
};

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

/* Find processor index for a service name. Returns (size_t)-1 if not found. */
static size_t find_processor(thrift_multiplexed_processor_t *mux,
                             const char *service_name)
{
    for (size_t i = 0; i < mux->count; i++) {
        if (strcmp(mux->service_names[i], service_name) == 0)
            return i;
    }
    return (size_t)-1;
}

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static int mux_process(void *self,
                       thrift_protocol_t *in,
                       thrift_protocol_t *out,
                       void *connection_context)
{
    (void)connection_context;

    thrift_multiplexed_processor_t *mux = STOR_SELF;
    thrift_status_t st;

    char *msg_name = NULL;
    t_message_type_t msg_type;
    int32_t seqid;

    /* Read the message begin */
    st = thrift_protocol_read_message_begin(in, (const char **)&msg_name,
                                            &msg_type, &seqid);
    if (st != THRIFT_STATUS_OK)
        return -1;

    /* If we failed to read the name, try to skip the struct */
    if (msg_name == NULL) {
        st = thrift_protocol_skip(in, T_STRUCT);
        (void)st;
        return -1;
    }

    /* Try to parse "service_name:function_name" */
    const char *sep = strstr(msg_name, SEPARATOR);
    const char *service_name = NULL;
    const char *function_name = NULL;
    size_t sep_len = 0;

    if (sep != NULL) {
        service_name = msg_name;
        sep_len = (size_t)(sep - msg_name);
        function_name = sep + 1;

        /* Find the processor for this service */
        size_t idx = (size_t)-1;
        for (size_t i = 0; i < mux->count; i++) {
            /* Compare up to sep_len chars */
            if (strncmp(mux->service_names[i], service_name, sep_len) == 0 &&
                mux->service_names[i][sep_len] == '\0') {
                idx = i;
                break;
            }
        }

        if (idx == (size_t)-1) {
            /* Service not found — skip struct, write error */
            st = thrift_protocol_skip(in, T_STRUCT);
            (void)st;
            free(msg_name);
            return -1;
        }

        /* Create stored message protocol with the actual function name */
        thrift_protocol_t *stored = NULL;
        st = thrift_protocol_stored_message_new(in, function_name,
                                                msg_type, seqid, &stored);
        if (st != THRIFT_STATUS_OK) {
            free(msg_name);
            return -1;
        }

        /* Dispatch to the per-service processor */
        int result = thrift_processor_process(
            (thrift_processor_t *)mux->processors[idx],
            stored, out, connection_context);

        /* Free the stored message protocol */
        thrift_protocol_t *stored_free = stored;
        thrift_protocol_free(stored_free);

        free(msg_name);
        return result;
    }

    /* No separator — use default processor */
    if (mux->default_name == NULL) {
        st = thrift_protocol_skip(in, T_STRUCT);
        (void)st;
        free(msg_name);
        return -1;
    }

    if (strcmp(mux->default_name, msg_name) == 0) {
        /* Default processor handles the message */
        int result = thrift_processor_process(
            (thrift_processor_t *)mux->processors[0],
            in, out, connection_context);
        free(msg_name);
        return result;
    }

    /* Not the default either — skip struct */
    st = thrift_protocol_skip(in, T_STRUCT);
    (void)st;
    free(msg_name);
    return -1;
}

static void mux_free(void *self)
{
    free(STOR_SELF->default_name);
    free(STOR_SELF->processors);
    free(STOR_SELF->service_names);
    free(self);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_multiplexed_processor_new(
    const char *default_name,
    thrift_multiplexed_processor_t **out)
{
    if (default_name == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_multiplexed_processor_t *mux =
        calloc(1, sizeof(*mux));
    if (mux == NULL)
        return THRIFT_STATUS_NOMEM;

    mux->vtable        = &mux_vtable;
    mux->default_name  = strdup(default_name);
    mux->processors    = NULL;
    mux->service_names = NULL;
    mux->count         = 0;
    mux->capacity      = 0;

    if (mux->default_name == NULL) {
        free(mux);
        return THRIFT_STATUS_NOMEM;
    }

    *out = mux;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_multiplexed_processor_register_processor(
    thrift_multiplexed_processor_t *mux,
    const char *service_name,
    thrift_processor_t *processor)
{
    if (mux == NULL || service_name == NULL || processor == NULL)
        return THRIFT_STATUS_INVAL;

    /* Check for duplicates */
    if (find_processor(mux, service_name) != (size_t)-1)
        return THRIFT_STATUS_INVAL;

    /* Expand array if needed */
    if (mux->count >= mux->capacity) {
        size_t new_capacity = mux->capacity == 0 ? 8 : mux->capacity * 2;
        const thrift_processor_t **new_processors =
            realloc(mux->processors, new_capacity * sizeof(*new_processors));
        const char **new_names =
            realloc(mux->service_names, new_capacity * sizeof(*new_names));
        if (new_processors == NULL || new_names == NULL) {
            free(new_processors);
            free(new_names);
            return THRIFT_STATUS_NOMEM;
        }
        mux->processors   = new_processors;
        mux->service_names = new_names;
        mux->capacity     = new_capacity;
    }

    mux->processors[mux->count]   = processor;
    mux->service_names[mux->count] = service_name;
    mux->count++;

    return THRIFT_STATUS_OK;
}

void thrift_multiplexed_processor_free(thrift_processor_t *p)
{
    if (p == NULL)
        return;
    thrift_multiplexed_processor_t *mux =
        (thrift_multiplexed_processor_t *)p;
    free(mux->default_name);
    free(mux->processors);
    free(mux->service_names);
    free(mux);
}

thrift_status_t thrift_multiplexed_processor_process(
    thrift_multiplexed_processor_t *mux,
    thrift_protocol_t *in,
    thrift_protocol_t *out,
    void *connection_context)
{
    if (mux == NULL || in == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;
    return thrift_processor_process((thrift_processor_t *)mux,
                                    in, out, connection_context);
}
