# C_c11 Test Suite — Work State

## Date
2026-05-14

---

## Completed

### 1. `test/c_c11/CMakeLists.txt` (50 lines)
- Builds two test targets: `test_c_c11_basic` and `test_c_c11_integration`
- Finds c_c11 library via `THRIFT_C_C11_ROOT` or auto-detects from parent dir
- Registers with CTest

### 2. `test/c_c11/src/test_c_c11_basic.c` (859 lines)
Unit tests using memory transports + protocol helpers (no generated code needed).

Tests:
- `test_types_binary` — Write/read i8, i16, i32, i64, double, bool via binary protocol
- `test_types_compact` — Same via compact protocol
- `test_collections` — Lists<i32>, sets<i32>, maps<string,string>, maps<i32,i32>
- `test_nested_collections` — map<i32,map<i32,i32>>, list<set<i32>>
- `test_binary_data` — Write/read 128 bytes (-128..127)
- `test_enum` — Write/read Numberz enum values (ONE=1, TWO=2, FIVE=5, EIGHT=8)
- `test_struct` — Write/read Xtruct with field names (string_thing, byte_thing, i32_thing, i64_thing)
- `test_struct_nest` — Xtruct2 containing Xtruct (nested struct round-trip)
- `test_framed` — Framed transport writing two strings
- `test_dispatch_roundtrip` — Write message through dispatch processor, verify echo

Each test returns 0 on success, 1 on failure. `main()` accumulates failures.

---

## In Progress — Needs Rewrite

### 3. `test/c_c11/src/test_c_c11_integration.c` — BROKEN (901 lines, corrupted)

The file was being written via iterative LLM interactions and got corrupted with thinking text mixed into the C source. It needs a complete rewrite.

**What it should be:**
Client/server integration test mirroring `test/c_glib/test_client.c` and `test/c_glib/test_server.c`.

**Architecture:**
- Single binary, supports two modes via `--server` flag:
  - `--server` flag → runs as server (listens on port, processes requests)
  - No `--server` → forks server in background, runs client tests, then kills server

**Server side:**
- `thrift_transport_server_socket_new("0.0.0.0", port, 0, &ss)` → `thrift_transport_open()`
- `thrift_dispatch_processor_new(g_methods, count, &processor)`
- `thrift_simple_server_new(server_transport, processor, &server)` → `server->vtable->serve(server)`

**Client side:**
- `thrift_socket_new("localhost", port, &socket)` → `thrift_buffered_transport_new(socket, &transport)` → `thrift_binary_protocol_new(transport, &protocol)` → `thrift_transport_open(socket)`

**Handlers (already designed, code exists in corrupted file but needs clean rewrite):**
1. `handler_test_void` — reads empty args, writes empty result
2. `handler_test_string` — echoes string arg back (field 0)
3. `handler_test_bool` — echoes bool arg back
4. `handler_test_byte` — echoes byte arg back
5. `handler_test_i32` — echoes i32 arg back
6. `handler_test_i64` — echoes i64 arg back
7. `handler_test_double` — echoes double arg back
8. `handler_test_binary` — echoes binary arg back (buf_len + buf)
9. `handler_test_struct` — echoes Xtruct (string_thing, byte_thing, i32_thing, i64_thing)
10. `handler_test_map` — echoes map<i32,i32> (reads entries, writes back immediately within field loop)
11. `handler_test_string_map` — echoes map<string,string>
12. `handler_test_set` — echoes set<i32>
13. `handler_test_list` — echoes list<i32>
14. `handler_test_enum` — echoes i32 enum value back
15. `handler_test_typedef` — echoes i64 typedef value back
16. `handler_test_multi` — takes two i32 args, returns first (field 0)
17. `handler_test_exception` — sends app exception if arg == "Xception", else success

**Dispatch table:** `g_methods[]` — NULL-terminated array of {name, handler} pairs

**Client test pattern:**
Each test function:
1. Writes request to protocol (message_begin + args_struct + message_end)
2. Flushes buffered transport
3. Reads response (message_begin → result_struct → field_by_fid → verify)
4. Returns 0 on success, 1 on failure

**Tests to implement (mirrors c_glib):**
- testVoid
- testString("Test") → verify "Test"
- testBool(true) → verify true
- testBool(false) → verify false
- testByte(1) → verify 1
- testByte(-1) → verify -1
- testI32(-1) → verify -1
- testI64(-34359738368) → verify
- testDouble(-5.2098523) → verify within epsilon
- testBinary(empty) → verify empty
- testBinary(256 bytes -128..127) → verify full round-trip
- testStruct({ "Zero", 1, -3, -5 }) → verify echo
- testMap({0→-10, 1→-9, 2→-8, 3→-7, 4→-6}) → verify echo
- testStringMap({ "a"→"2", "b"→"blah", "some"→"thing" }) → verify echo
- testSet({-2,-1,0,1,2}) → verify echo
- testList({-2,-1,0,1,2}) → verify echo
- testEnum(ONE/TWO/THREE/FIVE/EIGHT) → verify
- testTypedef(309858235082523) → verify
- testMulti(42, 99) → verify returns 42
- testException("Xception") → verify app exception
- testException("success") → verify success

**Key API notes:**
- `thrift_protocol_read_string()` → allocates, caller must free
- `thrift_protocol_read_binary()` → returns ptr into internal buffer, DO NOT free
- Constructor returns `thrift_status_t` — check `!= THRIFT_STATUS_OK`
- Read/write returns `int` (bytes), check `<= 0` for error
- `thrift_memory_transport_reset()` resets read offset to beginning
- `thrift_buffered_transport_flush()` flushes write buffer to underlying transport
- Handler signature: `int handler(thrift_protocol_t *in, thrift_protocol_t *out)`
- Dispatch table: NULL-terminated `{name, handler}` array

**Protocol write/read pattern for result:**
```c
// Write:
thrift_protocol_write_message_begin(proto, "MethodName", T_CALL, 1);
thrift_protocol_write_struct_begin(proto, "MethodName_args");
  // write args fields...
thrift_protocol_write_field_stop(proto);
thrift_protocol_write_struct_end(proto);
thrift_protocol_write_message_end(proto);

// Read:
thrift_protocol_read_message_begin(proto, &name, &type, &seqid);
// type == T_REPLY for normal result, T_APPLICATION_EXCEPTION for app exception
thrift_protocol_read_struct_begin(proto, &result_name);
  // read fields by fid:
  // fid==0 = success, fid==1+ = exception fields
thrift_protocol_read_struct_end(proto);
thrift_protocol_read_message_end(proto);
free((void *)name);
free((void *)result_name);
```

**Handler field-read pattern (map/set/list):**
The map/set/list entries must be read AND written within the same field loop iteration:
```c
if (fid == 1 && ft == T_MAP && !in_map) {
    thrift_protocol_read_map_begin(in, &kt, &vt, &map_size);
    in_map = 1;
    // Write result field 0:
    thrift_protocol_write_field_begin(out, NULL, T_MAP, 0);
    thrift_protocol_write_map_begin(out, kt, vt, map_size);
    for (size_t i = 0; i < map_size; i++) {
        // read key/val, write key/val
    }
    thrift_protocol_read_map_end(in);
    thrift_protocol_write_map_end(out);
    thrift_protocol_write_field_end(out);
}
```

---

## Build Commands

```bash
# Build c_c11 library first
cd lib/c_c11
rm -rf build && mkdir build && cd build
cmake .. -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Build c_c11 tests
cd ../../test/c_c11
rm -rf build && mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
ctest --output-on-failure
```

---

## Files to Create/Restore

| File | Status | Lines |
|---|---|---|
| `test/c_c11/CMakeLists.txt` | DONE | 50 |
| `test/c_c11/src/test_c_c11_basic.c` | DONE | 859 |
| `test/c_c11/src/test_c_c11_integration.c` | BROKEN — needs rewrite | 0 (corrupted) |
