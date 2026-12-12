---
name: c_c11 integration test development
description: Progress and state of c_c11 integration test development
type: project
---

## c_c11 Integration Tests - Current State

Working on integration tests for the c_c11 Thrift target (test/c_c11/).

### Files
- `test/c_c11/src/test_c_c11_integration.c` — Client/server integration test with 24 hand-written handlers
- `test/c_c11/cross/python/test_client.py` — Python client using generated code
- `test/c_c11/gen-py/` — Generated Python code + copied Thrift runtime

### Known Bugs Found
1. **TSocket.read() timeout bug**: Python TSocket times out even with data available on socket. Direct `handle.recv()` works. Appears to be a runtime-specific issue.
2. **Server closes connection after each request**: Simple server processes request but closes after response. Inner request loop broken.
3. **test_client.py bytes() bug**: `bytes(range(-128, 128))` → fix to `bytes(range(0, 256))`
4. **Debug logging in production**: SOCK_READ, SOCK_WRITE, SERVER:, DISPATCH:, [send_end] printf statements need removal

### Progress
- Raw socket test proves server sends correct wire format
- C integration test: testVoid passes, all others fail (protocol desync)
- Python cross-language test: fails due to TSocket timeout
- Need to fix TSocket issue or use raw socket wrapper for tests
