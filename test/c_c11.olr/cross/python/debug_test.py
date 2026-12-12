#!/usr/bin/env python3
"""Debug test: use raw socket instead of TBufferedTransport."""

import socket
import struct
import sys
import os
import time

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..', 'gen-py'))

from thrift.transport.TSocket import TSocket
from thrift.protocol.TBinaryProtocol import TBinaryProtocol
from ThriftTest.ThriftTest import Client


class RawSocketTransport:
    """Raw socket transport for testing."""
    def __init__(self, sock):
        self._sock = sock
        self._sock.settimeout(5.0)

    def open(self):
        pass

    def close(self):
        self._sock.close()

    def read(self, sz):
        data = b''
        while len(data) < sz:
            try:
                chunk = self._sock.recv(sz - len(data))
                if not chunk:
                    break
                data += chunk
            except socket.timeout:
                print("  [DEBUG] READ TIMEOUT waiting for {} bytes".format(sz))
                raise
        return data

    def write(self, data):
        return self._sock.send(data)

    def flush(self):
        pass

    def readAll(self, sz):
        return self.read(sz)

    def __getattr__(self, name):
        return getattr(self._sock, name)


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 9090

    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(5.0)
    sock.connect(('localhost', port))
    print("Connected to server on port {}".format(port))

    transport = RawSocketTransport(sock)
    protocol = TBinaryProtocol(transport)
    client = Client(protocol)

    print("\n=== testVoid ===")
    try:
        print("  Calling client.testVoid()...")
        sys.stdout.flush()
        client.testVoid()
        print("  OK: testVoid")
    except Exception as e:
        print("  FAIL: testVoid -> {}".format(e))
        import traceback
        traceback.print_exc()

    print("\n=== testString ===")
    try:
        print("  Calling client.testString('Hello')...")
        sys.stdout.flush()
        result = client.testString("Hello")
        print("  OK: testString -> '{}'".format(result))
    except Exception as e:
        print("  FAIL: testString -> {}".format(e))
        import traceback
        traceback.print_exc()

    sock.close()


if __name__ == '__main__':
    main()
