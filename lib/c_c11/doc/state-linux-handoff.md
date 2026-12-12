# Thrift C99 — Current Work State (Handoff to Linux)

## Date
2026-05-13

## Context
Building Apache Thrift C99 core library (binary + compact protocols, transports, dispatch processor, simple server).
Platform: Linux (GCC 14.2.0).

---

## Build Status

- **Compiler**: GCC 14.2.0, C11 standard, `-Wall -Wextra -Werror -pedantic`
- **Build**: `cd lib/c_c11 && rm -rf build && mkdir build && cd build && cmake .. -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)`
- **Tests**: 5/5 passing

### Passing Tests
- `test_memory_transport` — memory transport read/write
- `test_util` — utility functions
- `test_compact_protocol` — compact protocol type read/write
- `test_dispatch_processor` (2/2) — dispatch processor
- `test_integration` — binary roundtrip (7-field struct), compact roundtrip (7-field struct), framed transport roundtrip, dispatch multi-field

---

## Fixes Applied on Linux

### 1. `thrift_transport.c` — Parentheses in condition
**Line 61**: `buf == NULL && len > 0` needed parentheses due to `&&`/`||` precedence.
```c
// Before:
if (t == NULL || buf == NULL && len > 0 || bytes_read == NULL)
// After:
if (t == NULL || (buf == NULL && len > 0) || bytes_read == NULL)
```

### 2. `thrift_protocol.c` — Variadic macro compatibility
**Problem**: `THRIFT_PROTO_DISPATCH(proto, func)` with zero args fails with `-pedantic -std=c11` because `##__VA_ARGS__` is a GCC extension and `__VA_OPT__` requires C23.
**Fix**: Replaced macro-based dispatch with inline static functions — portable C11, no extensions needed.

### 3. `thrift_protocol_binary.c` — Array bounds in `bin_write_map_begin`
**Line 252**: `uint8_t header[3]` accessed indices 0-5.
**Fix**: Changed to `uint8_t header[6]`.

### 4. `thrift_transport_socket.c` — POSIX symbol visibility
**Problem**: `getaddrinfo`, `freeaddrinfo`, `strdup`, `struct addrinfo` undeclared with `-std=c11 -pedantic`.
**Fix**: Added `#define _POSIX_C_SOURCE 200809L` before includes.

### 5. `thrift_protocol_compact.c` — Type limits warning
**Problem**: `uint8_t` comparison against `T_STOP` (0) always false.
**Fix**: Changed to `elem_type < 2 || (t_type_t)elem_type > T_DOUBLE`.

### 6. `thrift_protocol_compact.c` — Uninitialized variable
**Line 688**: `name_len64` may be used uninitialized when `name == NULL` and early return path taken.
**Fix**: Initialized `name_len64 = 0`.

### 7. `thrift_transport_framed.c` — `bytes_written` reporting + flush
**Problem 1**: `*bytes_written = header_written + data_written` included 4-byte header in count, but contract is user-data bytes only.
**Fix**: Changed to `*bytes_written = data_written`.
**Problem 2**: `framed_flush` called `thrift_transport_flush(ft->underlying)` — unnecessary since framed writes immediately.
**Fix**: Changed to `(void)self; return THRIFT_STATUS_OK;`.

### 8. `CMakeLists.txt` — Missing `enable_testing()`
**Problem**: `add_test()` in test/ subdirectory not registered with ctest.
**Fix**: Added `enable_testing()` before `add_subdirectory(test)`.

### 9. `test_integration.c` — Framed transport test fix
**Problem**: Test saved buffer from `raw` after framed writes, but `get_buffer(raw, NULL)` returned NULL (NULL second arg = early return).
**Fix**: Changed to `get_buffer(raw, &buf_size)` passing non-NULL size pointer.

---

## Files Modified in This Session

| File | Change |
|---|---|
| `src/thrift/c_c11/thrift_transport.c` | Parentheses fix on line 61 |
| `src/thrift/c_c11/thrift_protocol.c` | Macro → inline functions for C11 compatibility |
| `src/thrift/c_c11/thrift_protocol_binary.c` | `header[3]` → `header[6]` in map_begin |
| `src/thrift/c_c11/thrift_transport_socket.c` | Added `_POSIX_C_SOURCE 200809L` |
| `src/thrift/c_c11/thrift_protocol_compact.c` | `name_len64` init, `elem_type` type-limits fix |
| `src/thrift/c_c11/thrift_transport_framed.c` | `bytes_written` contract, flush no-op |
| `src/thrift/c_c11/thrift_dispatch_processor.c` | Removed `DEBUG_DISPATCH` |
| `test/test_integration.c` | Framed test fix, debug cleanup |
| `CMakeLists.txt` | Added `enable_testing()` |

---

## Magic Number Standardization (Completed)

Created `thrift_constants.h` with ~45 named constants replacing raw numeric literals per coding.md hard rules.

### Constants Added
- **Wire sizes**: BINARY_FIELD_HEADER_SIZE, BINARY_STRING_LEN_SIZE, BINARY_MESSAGE_HEADER_SIZE, BINARY_I16/32/64_SIZE, BINARY_DOUBLE_SIZE
- **Varint**: VARINT_DATA_MASK, VARINT_CONTINUATION_MASK, VARINT_BITS_PER_BYTE, VARINT32/64_MAX_BYTES, VARINT32/64_SHIFT_LIMIT
- **Compact protocol**: COMPACT_TYPE_MASK, COMPACT_TYPE_SHIFT, COMPACT_FIELD_ID_MASK, COMPACT_FIELD_ID_SHIFT, COMPACT_FIELD_ID_DELTA_MASK, COMPACT_FIELD_ID_EXT_MASK, COMPACT_FIELD_ID_EXT_SHIFT, COMPACT_TYPE_BASE, COMPACT_FIELD_ID_THRESH, COMPACT_TYPE_DELTA_MAX, COMPACT_FIELD_ID_DELTA_EXT
- **Shifts**: SHIFT_8 through SHIFT_56
- **Masks**: BYTE_MASK, NIBBLE_MASK, MASK_16
- **Limits**: CHUNK_SIZE, MAX_STRING_LENGTH_BYTES, TRUE_BYTE, FALSE_BYTE, ZIGZAG_I32/64_SIGN
- **Skip sizes**: SKIP_BOOL/I16/I32/I64_SIZE, SKIP_DOUBLE_SIZE, SKIP_FIELD_STOP_SIZE

### Files Modified
| File | Changes |
|---|---|
| `thrift_constants.h` | Created with all named constants |
| `thrift_protocol_binary.c` | All `>> N`/`<< N` → `>> SHIFT_N`/`<< SHIFT_N`, `0x0000ffff` → MASK_16, `256` → CHUNK_SIZE |
| `thrift_protocol_compact.c` | `0x7f`/`0x80` → VARINT masks, `0x0f` → COMPACT_TYPE_MASK, `0x03` → COMPACT_FIELD_ID_DELTA_MASK, shifts → COMPACT_*, `0x00`/`0x01` → FALSE_BYTE/TRUE_BYTE, `67108864` → MAX_STRING_LENGTH_BYTES, doubles → SHIFT_* |
| `thrift_util.c` | `0x7f`/`0x80` → VARINT masks, `35`/`70` → VARINT32/64_SHIFT_LIMIT, `7` → VARINT_BITS_PER_BYTE |
| `thrift_util.h` | Byte-swap shifts → SHIFT_*/BYTE_MASK, zigzag shifts → ZIGZAG_* constants |
| `thrift_transport_framed.c` | `0xff` → BYTE_MASK, shifts → SHIFT_* |

### Build Status
- **Zero warnings** with `-Wall -Wextra -Werror -pedantic -std=c11`
- **All 5 tests passing**

---

## Phase 4: Memory Safety Fixes (Completed)

### Fix 10: `bin_read_byte` undefined behavior
**Problem**: Cast `int8_t*` to `int16_t*` and write 2 bytes through 1-byte pointer. ASan: stack-buffer-overflow.
**Fix**: Read into local `int16_t tmp`, extract low byte with `& BYTE_MASK`, assign to `*value`.

### Fix 11: Test memory leaks
**Problem**: `test_binary_roundtrip_multi` and `test_compact_roundtrip_multi` did not free `raw` transport. `test_framed_roundtrip` leaked `saved_data`.
**Fix**: Added `thrift_transport_free(raw)` after `proto_in` free. Removed double-free of `saved_data`.

### Fix 12: Test use-after-free
**Problem**: Added `thrift_protocol_free(proto)` at cleanup, but `proto` already freed after write phase. Double-free detected by ASan.
**Fix**: Only free `raw` at end (proto already freed by caller in existing code).

### ASan Verification
- All 5 tests pass under AddressSanitizer (`-fsanitize=address`)
- Zero memory leaks detected (leak-sanitizer clean)
- Zero stack/heap buffer overflows
- Zero use-after-free errors

---

## Known Issues / Open Questions

1. **Binary protocol `bin_read_string`**: empty string case returns `r` from `read_i32` (length read), not from the actual string read operation. Should check return value properly.
2. **`compact_read_struct_end`**: delegates to `compact_read_field_end` (returns 0). This is correct per compact protocol spec (no trailing bytes), but differs from binary protocol which delegates to `bin_read_field_stop`.
3. **Simple server**: only implemented as single-threaded accept loop, not a full server framework.

---

## Build Commands

```bash
cd lib/c_c11
rm -rf build && mkdir build && cd build
cmake .. -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
ctest --output-on-failure
```
