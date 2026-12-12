#!/usr/bin/env python3
"""Debug trace: raw socket + Python Thrift protocol to c_c11 server."""
import socket
import struct
import sys

# Minimal Python Thrift binary protocol implementation
def write_message_begin(name, msg_type, seqid):
    buf = struct.pack('>i', 0x80010000 | msg_type)
    buf += struct.pack('>i', len(name))
    buf += name.encode('utf-8')
    buf += struct.pack('>i', seqid)
    return buf

def write_struct_begin(name):
    # Binary protocol struct begin is implicit (0 bytes)
    return b''

def write_struct_end():
    # Binary protocol struct end is implicit (0 bytes)
    return b''

def write_field_stop():
    return struct.pack('b', 0)

def write_field_begin(type_byte, fid):
    return struct.pack('>bH', type_byte, fid)

def write_message_end():
    return b''

def write_i32(v):
    return struct.pack('>i', v)

def write_i64(v):
    return struct.pack('>q', v)

def write_double(v):
    return struct.pack('>d', v)

def write_string(s):
    if isinstance(s, str):
        s = s.encode('utf-8')
    return struct.pack('>i', len(s)) + s

def write_byte(v):
    return struct.pack('>b', v)

def write_bool(v):
    return struct.pack('b', 1 if v else 0)

def write_map_begin(kt, vt, size):
    return struct.pack('>bHH', 0x0E, kt, vt, size)

def write_set_begin(et, size):
    return struct.pack('>bH', 0x0F, et, size)

def write_list_begin(et, size):
    return struct.pack('>bH', 0x10, et, size)

def write_map_end():
    return b''

def write_set_end():
    return b''

def write_list_end():
    return b''

T_BYTE = 0x01
T_BOOL = 0x02
T_I16 = 0x03
T_I32 = 0x04
T_I64 = 0x06
T_DOUBLE = 0x07
T_STRING = 0x0C
T_CALL = 1
T_REPLY = 0

def parse_response(sock):
    """Read one complete Thrift response from socket."""
    data = b''
    while len(data) < 16:  # Need at least message header
        chunk = sock.recv(4096)
        if not chunk:
            break
        data += chunk

    # Parse message header
    if len(data) < 16:
        return None, None, data

    version = struct.unpack('>H', data[0:2])[0]
    msg_type = data[2]
    name_len = struct.unpack('>i', data[3:7])[0]
    name = data[7:7+name_len].decode('utf-8')
    msg_type2, seqid = struct.unpack('>bi', data[7+name_len:11+name_len])
    print(f"  [server] msg: name={name}, type={msg_type}, seqid={seqid}, version=0x{version:04X}")

    data = data[11+name_len:]

    # Skip struct
    pos = 0
    while pos < len(data):
        if data[pos:pos+1] == b'\x00':
            # Field stop
            pos += 1
            break
        # Field begin: 1 byte type + 2 byte ID
        if pos + 3 > len(data):
            # Need more data
            chunk = sock.recv(4096)
            if not chunk:
                break
            data += chunk
            continue
        ftype = data[pos]
        fid = struct.unpack('>H', data[pos+1:pos+3])[0]
        pos += 3
        print(f"  [server] field: type=0x{ftype:02X}, id={fid}")
        # Skip value based on type
        if ftype == T_I32:
            pos += 4
        elif ftype == T_I64:
            pos += 8
        elif ftype == T_DOUBLE:
            pos += 8
        elif ftype == T_BYTE:
            pos += 1
        elif ftype == T_BOOL:
            pos += 1
        elif ftype == T_STRING:
            if pos + 4 > len(data):
                chunk = sock.recv(4096)
                if not chunk:
                    break
                data += chunk
            slen = struct.unpack('>i', data[pos:pos+4])[0]
            print(f"    string({slen}): {data[pos+4:pos+4+slen]}")
            pos += 4 + slen
        else:
            pos += 4  # skip unknown

    # Skip struct end + message end (both 0 bytes in binary protocol)
    return name, msg_type2, data[pos:]


def send_request(sock, method, args_bytes):
    """Send a Thrift request."""
    msg = write_message_begin(method, T_CALL, 1)
    msg += write_struct_begin('')
    msg += args_bytes
    msg += write_field_stop()
    msg += write_struct_end()
    msg += write_message_end()
    sock.sendall(msg)
    print(f"  [client] sent {len(msg)} bytes for {method}")


port = int(sys.argv[1]) if len(sys.argv) > 1 else 9091
print(f"Connecting to server on port {port}")

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
sock.connect(('127.0.0.1', port))
sock.settimeout(5.0)

# Test 1: testVoid
print("\n=== testVoid ===")
send_request(sock, 'testVoid', b'')
name, mtype, rest = parse_response(sock)
print(f"  Result: name={name}, type={mtype}, extra={len(rest)} bytes")

# Test 2: testString
print("\n=== testString ===")
args = write_field_begin(T_STRING, 1) + write_string('Test')
send_request(sock, 'testString', args)
name, mtype, rest = parse_response(sock)
print(f"  Result: name={name}, type={mtype}, extra={len(rest)} bytes")

# Test 3: testI32
print("\n=== testI32 ===")
args = write_field_begin(T_I32, 1) + write_i32(-1)
send_request(sock, 'testI32', args)
name, mtype, rest = parse_response(sock)
print(f"  Result: name={name}, type={mtype}, extra={len(rest)} bytes")

sock.close()
print("\nDone")
