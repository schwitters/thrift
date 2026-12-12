#!/usr/bin/env python3
"""Minimal test: just testVoid with raw socket to see wire format."""

import socket
import struct
import sys
import os
import time

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..', 'gen-py'))


def pack_i32(value):
    """Pack an i32 in big-endian, handling unsigned values."""
    value = value & 0xFFFFFFFF
    if value > 0x7FFFFFFF:
        value = value - 0x100000000
    return struct.pack('>i', value)


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 9090
    timeout = 5

    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(timeout)
    sock.connect(('localhost', port))
    print("Connected to server on port {}".format(port))

    # Send testVoid request
    print("\nSending testVoid request...")
    seqid = 0

    # Message header
    version = 0x80010001  # T_BINARY_VERSION_1 | T_CALL
    msg_header = pack_i32(version)
    msg_header += pack_i32(len("testVoid"))
    msg_header += b"testVoid"
    msg_header += pack_i32(seqid)
    sock.sendall(msg_header)
    print("  Sent message header ({} bytes)".format(len(msg_header)))

    # Args struct
    sock.sendall(b'\x00')  # struct begin
    sock.sendall(b'\x00\x00')  # field stop
    sock.sendall(b'\x00')  # struct end
    sock.sendall(b'\x00')  # message end
    print("  Sent args struct and message end")

    # Read response
    print("\nWaiting for response...")
    start = time.time()
    try:
        response = b''
        while True:
            chunk = sock.recv(4096)
            if not chunk:
                break
            response += chunk
            print("  Received {} bytes: {}".format(len(response), response.hex()))
            if time.time() - start > timeout:
                print("  TIMEOUT!")
                break

        if response:
            # Parse version
            version = struct.unpack('>i', response[:4])[0]
            print("\nResponse version: 0x{:08X} ({})".format(version & 0xFFFFFFFF, version))
            if (version & 0xFFFF0000) != 0x80010000:
                print("  WARNING: Unexpected version bits")

            msg_type = version & 0xFF
            print("  Message type: {} (2=T_REPLY)".format(msg_type))

            # Read name length
            name_len = struct.unpack('>i', response[4:8])[0]
            print("  Name length: {}".format(name_len))

            # Read name
            name = response[8:8+name_len].decode('utf-8')
            print("  Name: {}".format(name))

            # Read seqid
            resp_seqid = struct.unpack('>i', response[8+name_len:12+name_len])[0]
            print("  Seqid: {}".format(resp_seqid))

            # Read result struct
            rest = response[12+name_len:]
            print("  Remaining bytes: {}".format(len(rest)))
            print("  Remaining hex: {}".format(rest.hex()))

            if rest:
                print("  Struct begin: 0x{:02X}".format(rest[0]))
                if len(rest) > 2:
                    print("  Field type: 0x{:02X}, ID: {}".format(rest[1], struct.unpack('>h', rest[1:3])[0]))
                if len(rest) > 3:
                    print("  Field stop: 0x{:02X} 0x{:02X}".format(rest[-2], rest[-1]))

        else:
            print("  No response received")

    except socket.timeout:
        print("  TIMEOUT after {} seconds".format(timeout))

    sock.close()


if __name__ == '__main__':
    main()
