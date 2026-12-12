#define _POSIX_C_SOURCE 200809L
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

/*
 * Thrift Tutorial — c_c11 Client
 *
 * Demonstrates the c_c11 (pure C11) client pattern using the generated
 * calculator_client_t to call Calculator service methods:
 *   ping(), add(), calculate(), zip()
 *
 * Unlike c_glib (GObject-based), this version uses plain structs,
 * raw pointers, and error-returning functions.
 */

#include <stdio.h>
#include <stdlib.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport_socket.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"

#include "tutorial.h"

/* Stubs for generated calculator_process handlers — never called by client */
int calculator_ping_handler(void *user_data, thrift_protocol_t *protocol)
{
    (void)user_data; (void)protocol; return 0;
}
int calculator_add_handler(void *user_data, thrift_protocol_t *protocol)
{
    (void)user_data; (void)protocol; return 0;
}
int calculator_calculate_handler(void *user_data, thrift_protocol_t *protocol)
{
    (void)user_data; (void)protocol; return 0;
}
int calculator_zip_handler(void *user_data, thrift_protocol_t *protocol)
{
    (void)user_data; (void)protocol; return 0;
}

/* Standalone client functions — generated but not in header */
extern int calculator_ping(calculator_client_t *self);
extern int calculator_add(calculator_client_t *self,
                          const int32_t *arg_num1, const int32_t *arg_num2,
                          int32_t *result);
extern int calculator_calculate(calculator_client_t *self,
                                const int32_t *arg_logid, const work_t *arg_w,
                                int32_t *result);
extern int calculator_zip(calculator_client_t *self);

/* ------------------------------------------------------------------ */
/* Helper: manual getStruct call (SharedService method, not generated) */
/* ------------------------------------------------------------------ */

static int client_get_struct(thrift_transport_t *transport,
                             thrift_protocol_t *proto,
                             int32_t key,
                             int32_t *out_key,
                             const char **out_value)
{
    if (thrift_protocol_write_message_begin(proto, "getStruct", T_CALL, 1) < 0)
        return -1;
    if (thrift_protocol_write_struct_begin(proto, "getStruct_args") < 0)
        return -1;
    if (thrift_protocol_write_field_begin(proto, "key", T_I32, 1) < 0)
        return -1;
    if (thrift_protocol_write_i32(proto, key) < 0)
        return -1;
    if (thrift_protocol_write_field_end(proto) < 0)
        return -1;
    if (thrift_protocol_write_field_stop(proto) < 0)
        return -1;
    if (thrift_protocol_write_struct_end(proto) < 0)
        return -1;
    if (thrift_protocol_write_message_end(proto) < 0)
        return -1;
    if (thrift_transport_flush(transport) < 0)
        return -1;

    /* Read response */
    const char *fname = NULL;
    t_message_type_t msg_type = 0;
    int32_t ret_seq = 0;
    if (thrift_protocol_read_message_begin(proto, &fname, &msg_type, &ret_seq) < 0)
        return -1;

    if (msg_type == T_EXCEPTION) {
        if (thrift_protocol_skip(proto, T_STRUCT) < 0) return -1;
        if (thrift_protocol_read_message_end(proto) < 0) return -1;
        free((void *)fname);
        return -1;
    }

    /* Read result struct */
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
        free((void *)fname);
        return -1;
    }
    {
        const char *field_name = NULL;
        t_type_t ft;
        int16_t fid;
        while (1) {
            if (thrift_protocol_read_field_begin(proto, &field_name, &ft, &fid) < 0) {
                free((void *)fname);
                return -1;
            }
            if (ft == T_STOP) break;
            if (fid == 0 && ft == T_STRUCT) {
                /* Read shared_struct */
                if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
                    free((void *)fname);
                    return -1;
                }
                {
                    const char *sname = NULL;
                    t_type_t sft;
                    int16_t sfid;
                    while (1) {
                        if (thrift_protocol_read_field_begin(proto, &sname, &sft, &sfid) < 0) {
                            free((void *)fname);
                            return -1;
                        }
                        if (sft == T_STOP) break;
                        if (sfid == 1 && sft == T_I32) {
                            thrift_protocol_read_i32(proto, out_key);
                        } else if (sfid == 2 && sft == T_STRING) {
                            thrift_protocol_read_string(proto, out_value);
                        } else {
                            thrift_protocol_skip(proto, sft);
                        }
                        if (thrift_protocol_read_field_end(proto) < 0) {
                            free((void *)fname);
                            return -1;
                        }
                    }
                }
                if (thrift_protocol_read_struct_end(proto) < 0) {
                    free((void *)fname);
                    return -1;
                }
            } else {
                thrift_protocol_skip(proto, ft);
            }
            if (thrift_protocol_read_field_end(proto) < 0) {
                free((void *)fname);
                return -1;
            }
        }
    }
    if (thrift_protocol_read_struct_end(proto) < 0) {
        free((void *)fname);
        return -1;
    }
    if (thrift_protocol_read_message_end(proto) < 0) {
        free((void *)fname);
        return -1;
    }
    free((void *)fname);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Helper: read an exception from the protocol                         */
/* ------------------------------------------------------------------ */

static int read_exception(thrift_protocol_t *proto,
                          invalid_operation_t *exc)
{
    const char *fname = NULL;
    t_message_type_t msg_type = 0;
    int32_t seq = 0;
    if (thrift_protocol_read_message_begin(proto, &fname, &msg_type, &seq) < 0)
        return -1;

    if (msg_type != T_EXCEPTION) {
        /* Not an exception — read as normal result */
        free((void *)fname);
        return 1; /* signal: not an exception */
    }

    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
        free((void *)fname);
        return -1;
    }
    {
        const char *field_name = NULL;
        t_type_t ft;
        int16_t fid;
        while (1) {
            if (thrift_protocol_read_field_begin(proto, &field_name, &ft, &fid) < 0) {
                free((void *)fname);
                return -1;
            }
            if (ft == T_STOP) break;
            if (fid == 1 && ft == T_I32) {
                thrift_protocol_read_i32(proto, &exc->what_op);
                exc->__isset |= 1;
            } else if (fid == 2 && ft == T_STRING) {
                const char *tmp_str = NULL;
                thrift_protocol_read_string(proto, &tmp_str);
                exc->why = (char *)tmp_str;
                exc->__isset |= 2;
            } else {
                thrift_protocol_skip(proto, ft);
            }
            if (thrift_protocol_read_field_end(proto) < 0) {
                free((void *)fname);
                return -1;
            }
        }
    }
    if (thrift_protocol_read_struct_end(proto) < 0) {
        free((void *)fname);
        return -1;
    }
    if (thrift_protocol_read_message_end(proto) < 0) {
        free((void *)fname);
        return -1;
    }
    free((void *)fname);
    return 0; /* success — was an exception */
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

int main(void)
{
    thrift_transport_t *socket_t = NULL;
    thrift_transport_t *transport = NULL;
    thrift_protocol_t *proto = NULL;
    calculator_client_t *client = NULL;

    work_t *work = NULL;
    invalid_operation_t *invalid_op = NULL;

    int32_t sum;
    int32_t diff;

    int32_t exit_status = 0;

    /* Create transport stack:
       socket → buffered transport → binary protocol */
    if (thrift_socket_new("localhost", 9090, &socket_t) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create socket\n");
        return 1;
    }

    if (thrift_buffered_transport_new(socket_t, &transport) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create buffered transport\n");
        exit_status = 1;
        goto cleanup;
    }

    if (thrift_binary_protocol_new(transport, &proto) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create protocol\n");
        exit_status = 1;
        goto cleanup;
    }

    if (thrift_transport_open(transport) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to open transport\n");
        exit_status = 1;
        goto cleanup;
    }

    /* Create Calculator client */
    client = calculator_client_new(transport);
    if (!client) {
        fprintf(stderr, "Failed to create client\n");
        exit_status = 1;
        goto cleanup;
    }

    /* Create Work struct (reused across calls) */
    work = work_alloc();
    if (!work) {
        fprintf(stderr, "work_alloc failed\n");
        exit_status = 1;
        goto cleanup;
    }

    /* Create InvalidOperation struct (for exception handling) */
    invalid_op = invalid_operation_alloc();
    if (!invalid_op) {
        fprintf(stderr, "invalid_operation_alloc failed\n");
        exit_status = 1;
        goto cleanup;
    }

    /* --- ping() --- */
    puts("ping()");
    {
        /* Manual ping call — generated calculator_ping checks __isset on
           a zero-field result, so it always returns -1. Instead we do a
           minimal call: write empty args, read T_REPLY message. */
        if (thrift_protocol_write_message_begin(proto, "ping", T_CALL, 1) < 0) {
            fprintf(stderr, "ping write failed\n");
            exit_status = 1;
            goto cleanup;
        }
        if (thrift_protocol_write_struct_begin(proto, "ping_args") < 0) {
            fprintf(stderr, "ping struct begin failed\n");
            exit_status = 1;
            goto cleanup;
        }
        if (thrift_protocol_write_field_stop(proto) < 0) {
            fprintf(stderr, "ping field stop failed\n");
            exit_status = 1;
            goto cleanup;
        }
        if (thrift_protocol_write_struct_end(proto) < 0) {
            fprintf(stderr, "ping struct end failed\n");
            exit_status = 1;
            goto cleanup;
        }
        if (thrift_protocol_write_message_end(proto) < 0) {
            fprintf(stderr, "ping message end failed\n");
            exit_status = 1;
            goto cleanup;
        }
        if (thrift_transport_flush(transport) < 0) {
            fprintf(stderr, "ping flush failed\n");
            exit_status = 1;
            goto cleanup;
        }
        {
            const char *fname = NULL;
            t_message_type_t mt = 0;
            int32_t sq = 0;
            if (thrift_protocol_read_message_begin(proto, &fname, &mt, &sq) < 0) {
                fprintf(stderr, "ping read failed\n");
                exit_status = 1;
                goto cleanup;
            }
            if (mt == T_EXCEPTION) {
                if (thrift_protocol_skip(proto, T_STRUCT) < 0) {
                    free((void *)fname);
                    exit_status = 1;
                    goto cleanup;
                }
                if (thrift_protocol_read_message_end(proto) < 0) {
                    free((void *)fname);
                    exit_status = 1;
                    goto cleanup;
                }
                free((void *)fname);
                fprintf(stderr, "ping exception\n");
                exit_status = 1;
                goto cleanup;
            }
            /* Read result struct (empty for ping) */
            if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            {
                const char *fn; t_type_t ft; int16_t fi;
                while (1) {
                    if (thrift_protocol_read_field_begin(proto, &fn, &ft, &fi) < 0) {
                        free((void *)fname);
                        exit_status = 1;
                        goto cleanup;
                    }
                    if (ft == T_STOP) break;
                    thrift_protocol_skip(proto, ft);
                    if (thrift_protocol_read_field_end(proto) < 0) {
                        free((void *)fname);
                        exit_status = 1;
                        goto cleanup;
                    }
                }
            }
            if (thrift_protocol_read_struct_end(proto) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            if (thrift_protocol_read_message_end(proto) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            free((void *)fname);
        }
    }

    /* --- add() --- */
    {
        int32_t a = 1, b = 1;
        fprintf(stderr, "[DBG] calling calculator_add\n");
        fflush(stderr);
        if (calculator_add(client, &a, &b, &sum) < 0) {
            fprintf(stderr, "add() failed\n");
            exit_status = 1;
            goto cleanup;
        }
    }
    fprintf(stderr, "[DBG] add returned sum=%d\n", sum);
    fflush(stderr);
    printf("1+1=%d\n", sum);

    /* --- calculate() — divide by zero (expect InvalidOperation) --- */
    work->num1 = 1;
    work->num2 = 0;
    work->op = DIVIDE;
    fprintf(stderr, "[DBG] set work for calculate\n");
    fflush(stderr);

    printf("Attempting to divide by zero...\n");
    int32_t logid_val = 42;
    fprintf(stderr, "[DBG] calling calculator_calculate\n");
    fflush(stderr);
    if (calculator_calculate(client, &logid_val, work, &sum) < 0) {
        /* Read the exception from the protocol */
        int rc = read_exception(proto, invalid_op);
        if (rc < 0) {
            fprintf(stderr, "Failed to read exception\n");
            exit_status = 1;
            goto cleanup;
        }
        if (rc == 0) {
            /* Was an exception */
            printf("InvalidOperation: %s\n",
                   invalid_op->why ? invalid_op->why : "(null)");
        } else {
            /* Was a normal result — skip it */
            const char *fname = NULL;
            t_message_type_t mt = 0;
            int32_t sq = 0;
            if (thrift_protocol_read_message_begin(proto, &fname, &mt, &sq) < 0) {
                exit_status = 1;
                goto cleanup;
            }
            if (thrift_protocol_skip(proto, T_STRUCT) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            free((void *)fname);
            if (thrift_protocol_read_message_end(proto) < 0) {
                exit_status = 1;
                goto cleanup;
            }
            puts("Whoa? We can divide by zero!");
        }
    }
    else {
        /* No socket error — check if exception was returned */
        int rc = read_exception(proto, invalid_op);
        if (rc < 0) {
            fprintf(stderr, "Failed to read exception\n");
            exit_status = 1;
            goto cleanup;
        }
        if (rc == 0) {
            /* Was an exception */
            printf("InvalidOperation: %s\n",
                   invalid_op->why ? invalid_op->why : "(null)");
        } else {
            /* Was a normal result — read it */
            const char *fname = NULL;
            t_message_type_t mt = 0;
            int32_t sq = 0;
            if (thrift_protocol_read_message_begin(proto, &fname, &mt, &sq) < 0) {
                exit_status = 1;
                goto cleanup;
            }
            if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            {
                const char *field_name = NULL;
                t_type_t ft;
                int16_t fid;
                while (1) {
                    if (thrift_protocol_read_field_begin(proto, &field_name, &ft, &fid) < 0) {
                        free((void *)fname);
                        exit_status = 1;
                        goto cleanup;
                    }
                    if (ft == T_STOP) break;
                    thrift_protocol_skip(proto, ft);
                    if (thrift_protocol_read_field_end(proto) < 0) {
                        free((void *)fname);
                        exit_status = 1;
                        goto cleanup;
                    }
                }
            }
            if (thrift_protocol_read_struct_end(proto) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            if (thrift_protocol_read_message_end(proto) < 0) {
                free((void *)fname);
                exit_status = 1;
                goto cleanup;
            }
            free((void *)fname);
            printf("1/0=%d (unexpected!)\n", sum);
        }
    }

    /* --- calculate() — subtract (reusing work struct) --- */
    work->num1 = 15;
    work->num2 = 10;
    work->op = SUBTRACT;

    if (calculator_calculate(client, NULL, work, &diff) < 0) {
        fprintf(stderr, "calculate() failed unexpectedly\n");
        exit_status = 1;
        goto cleanup;
    }
    printf("15-10=%d\n", diff);

    /* --- zip() — oneway method --- */
    puts("zip()");
    calculator_zip(client);
    /* Oneway: no response expected */

    /* --- getStruct() — SharedService method (manual) --- */
    {
        int32_t key = 0;
        const char *value = NULL;

        puts("getStruct(1)");
        if (client_get_struct(transport, proto, 1, &key, &value) < 0) {
            fprintf(stderr, "getStruct() failed\n");
            exit_status = 1;
            goto cleanup;
        }
        printf("Check log: key=%d, value=%s\n", key, value ? value : "(null)");
    }

cleanup:
    if (client) calculator_client_free(client);
    if (work) work_free(work);
    if (invalid_op) invalid_operation_free(invalid_op);
    if (proto) thrift_protocol_free(proto);
    if (transport) {
        thrift_transport_close(transport);
        thrift_transport_free(transport);
    }

    return exit_status;
}
