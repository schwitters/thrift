#!/usr/bin/env python3
"""
Python client for cross-language testing of the c_c11 Thrift server.

Uses the Thrift runtime from lib/py/src and generated code from the
ThriftTest.thrift IDL.

Usage:
    ./test_client.py [--server PORT] [--client PORT] [--port PORT]

    --server    Run as server (blocks)
    --client    Run as client (connects to server)
    --port PORT Port number (default: 9090)
"""

import sys
import os
import signal
import argparse
import time

# Add gen-py to path for the thrift/ package and generated code
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..', 'gen-py'))

from thrift.transport.TSocket import TSocket
from thrift.transport.TTransport import TBufferedTransport
from thrift.protocol.TBinaryProtocol import TBinaryProtocol

# Add generated code path
gen_py_dir = os.path.join(os.path.dirname(__file__), '..', '..', 'gen-py')
if os.path.isdir(gen_py_dir):
    sys.path.insert(0, gen_py_dir)

from ThriftTest.ThriftTest import Client


def run_server(port):
    """Run a simple Thrift server (stub - uses dispatch processor internally)."""
    # In a full implementation, this would use the c_c11 server
    # For cross-language testing, we rely on the c_c11 server binary
    pass


def run_client(port):
    """Run the test client."""
    transport = TSocket('localhost', port)
    transport.setTimeout(5000)  # 5 second timeout
    transport = TBufferedTransport(transport)
    protocol = TBinaryProtocol(transport)
    client = Client(protocol)

    try:
        transport.open()
    except Exception as e:
        print("Failed to open connection: {}".format(e))
        return 1

    tests_passed = 0
    tests_failed = 0

    def test(name, fn):
        nonlocal tests_passed, tests_failed
        try:
            result = fn()
            print("  OK: {} -> {}".format(name, result))
            tests_passed += 1
        except Exception as e:
            print("  FAIL: {} -> {}".format(name, e))
            tests_failed += 1

    print("=== Testing c_c11 server on port {} ===".format(port))

    print("testVoid:")
    sys.stdout.flush()
    try:
        print("  Sending testVoid request...", end='', flush=True)
        client.testVoid()
        print(" OK: testVoid")
        tests_passed += 1
    except Exception as e:
        print(" FAIL: testVoid -> {}".format(e), flush=True)
        tests_failed += 1

    print("testString:")
    test("testString", lambda: client.testString("Hello c_c11!"))

    print("testBool:")
    test("testBool(true)", lambda: client.testBool(True))
    test("testBool(false)", lambda: client.testBool(False))

    print("testByte:")
    test("testByte(42)", lambda: client.testByte(42))
    test("testByte(-1)", lambda: client.testByte(-1))

    print("testI32:")
    test("testI32(-1)", lambda: client.testI32(-1))
    test("testI32(99999)", lambda: client.testI32(99999))

    print("testI64:")
    test("testI64(-34359738368)", lambda: client.testI64(-34359738368))

    print("testDouble:")
    test("testDouble(-5.2098523)", lambda: client.testDouble(-5.2098523))

    print("testBinary:")
    data = bytes(range(-128, 128))  # 256 bytes
    test("testBinary({} bytes)".format(len(data)), lambda: client.testBinary(data))

    print("testStruct:")
    from ThriftTest.ttypes import Xtruct
    x = Xtruct(string_thing="Zero", byte_thing=1, i32_thing=-3, i64_thing=-5)
    test("testStruct", lambda: client.testStruct(x))

    print("testMap:")
    test("testMap", lambda: client.testMap({i: i - 10 for i in range(5)}))

    print("testSet:")
    test("testSet", lambda: client.testSet({-2, -1, 0, 1, 2}))

    print("testList:")
    test("testList", lambda: client.testList([-2, -1, 0, 1, 2]))

    print("testEnum:")
    from ThriftTest.ttypes import Numberz
    test("testEnum(ONE)", lambda: client.testEnum(Numberz.ONE))
    test("testEnum(TWO)", lambda: client.testEnum(Numberz.TWO))
    test("testEnum(FIVE)", lambda: client.testEnum(Numberz.FIVE))
    test("testEnum(EIGHT)", lambda: client.testEnum(Numberz.EIGHT))

    print("testTypedef:")
    test("testTypedef(309858235082523)", lambda: client.testTypedef(309858235082523))

    print("testMulti:")
    test("testMulti(42, 99)", lambda: client.testMulti(42, 99))

    print("\n=== Results ===")
    print("Passed: {}, Failed: {}".format(tests_passed, tests_failed))

    transport.close()
    return 0 if tests_failed == 0 else 1


def main():
    parser = argparse.ArgumentParser(description='Cross-language test for c_c11 Thrift server')
    parser.add_argument('--server', action='store_true', help='Run as server')
    parser.add_argument('--client', action='store_true', help='Run as client')
    parser.add_argument('--port', type=int, default=9090, help='Port number')
    args = parser.parse_args()

    if args.server:
        run_server(args.port)
    elif args.client:
        sys.exit(run_client(args.port))
    else:
        # Default: run client
        sys.exit(run_client(args.port))


if __name__ == '__main__':
    main()
