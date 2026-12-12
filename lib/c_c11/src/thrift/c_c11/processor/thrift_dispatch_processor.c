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

#include "thrift/c_c11/processor/thrift_dispatch_processor.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int dispatch_process(void *self,
                            thrift_protocol_t *in,
                            thrift_protocol_t *out,
                            void *connection_context);
static void dispatch_free(void *self);

static const thrift_processor_vtable_t dispatch_vtable = {
    .process = dispatch_process,
    .free    = dispatch_free,
};

/* ------------------------------------------------------------------ */
/* Processor VTable implementation                                     */
/* ------------------------------------------------------------------ */

static int dispatch_process(void *self,
                            thrift_protocol_t *in,
                            thrift_protocol_t *out,
                            void *connection_context)
{
    thrift_dispatch_processor_t *dp =
        (thrift_dispatch_processor_t *)self;
    (void)connection_context;

    /* Read message begin */
    const char *name = NULL;
    t_message_type_t type = 0;
    int32_t seqid = 0;
    int r = thrift_protocol_read_message_begin(in, &name, &type, &seqid);
    if (r < 0) {
        free((void *)name);
        return r;
    }

    /* Look up method handler */
    thrift_dispatch_fn handler = NULL;
    size_t i;
    for (i = 0; i < dp->method_count; i++) {
        if (dp->methods[i].name != NULL &&
            strcmp(dp->methods[i].name, name) == 0) {
            handler = dp->methods[i].handler;
            break;
        }
    }

    /* If method not found, send an exception */
    if (handler == NULL) {
        /* Write exception response: args struct */
        thrift_protocol_write_message_begin(out, name, T_EXCEPTION, seqid);
        thrift_protocol_write_struct_begin(out, "MethodNotFound_result");

        int32_t ecode = 0; /* UnknownMethod exception code */
        thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
        thrift_protocol_write_i32(out, ecode);
        thrift_protocol_write_field_end(out);

        thrift_protocol_write_field_begin(out, NULL, T_STRING, 2);
        thrift_protocol_write_string(out, "Unknown method");
        thrift_protocol_write_field_end(out);

        thrift_protocol_write_field_stop(out);
        thrift_protocol_write_struct_end(out);
        thrift_protocol_write_message_end(out);
    } else {
        /* Write message begin for success response */
        int wb = thrift_protocol_write_message_begin(out, name, T_REPLY, seqid);
        if (wb < 0) {
            free((void *)name);
            return -1;
        }

        /* Call the handler — it reads args and writes the result struct */
        int hr = handler(in, out);

        /* If handler returned error, send exception response */
        if (hr < 0) {
            /* Discard handler's partial response — re-write as exception */
            int er = thrift_protocol_write_message_begin(out, name,
                                                         T_EXCEPTION, seqid);
            if (er < 0)
                return -1;
            er = thrift_protocol_write_struct_begin(out,
                                                    "MethodNotFound_result");
            if (er < 0)
                return -1;
            int32_t ecode = -1; /* Internal error */
            er = thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
            if (er < 0)
                return -1;
            er = thrift_protocol_write_i32(out, ecode);
            if (er < 0)
                return -1;
            er = thrift_protocol_write_field_end(out);
            if (er < 0)
                return -1;
            thrift_protocol_write_field_stop(out);
            thrift_protocol_write_struct_end(out);
        }

        thrift_protocol_write_message_end(out);
    }

    /* Free the name allocated by read_message_begin */
    if (name)
        free((void *)name);

    return 0;
}

static void dispatch_free(void *self)
{
    thrift_dispatch_processor_t *dp = (thrift_dispatch_processor_t *)self;
    (void)dp;
    free(dp);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_dispatch_processor_new(
    const thrift_dispatch_method_t *methods,
    size_t method_count,
    thrift_processor_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_dispatch_processor_t *dp = calloc(1, sizeof(*dp));
    if (dp == NULL)
        return THRIFT_STATUS_NOMEM;

    dp->vtable         = &dispatch_vtable;
    dp->methods        = (thrift_dispatch_method_t *)methods;
    dp->method_count   = method_count;

    *out = (thrift_processor_t *)dp;
    return THRIFT_STATUS_OK;
}

void thrift_dispatch_processor_free(thrift_processor_t *p)
{
    thrift_processor_free(p);
}
