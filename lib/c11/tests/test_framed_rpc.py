# SPDX-License-Identifier: Apache-2.0
"""Exercise C/Python RPC peers over framed TCP (TFramedTransport wire format)."""
import contextlib
import importlib.util
import pathlib
import selectors
import socket
import struct
import subprocess
import sys

PROCESS_TIMEOUT_SECONDS = 10
NETWORK_TIMEOUT_SECONDS = 3
NETWORK_TIMEOUT_MILLISECONDS = 3000
EXECUTABLE_ARGUMENT = 1
LIB_DIRECTORY_PARENT = 2
REQUEST_VALUE = 42
REQUEST_SEQUENCE = 7
REQUEST_COUNT = 2
UNTIL_EOF_CALLS = 3
ARGUMENT_FIELD = 1
SUCCESS_FIELD = 0
LISTEN_BACKLOG = 1
LOOPBACK = "127.0.0.1"
FRAME_HEADER = struct.Struct("!i")


@contextlib.contextmanager
def process(command, expect_success=True):
    child = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        yield child
        output, errors = child.communicate(timeout=PROCESS_TIMEOUT_SECONDS)
        if bool(child.returncode) == expect_success:
            raise RuntimeError(f"Unexpected exit {child.returncode} for {command}: {output} {errors}")
    finally:
        if child.poll() is None:
            child.kill()
        child.communicate(timeout=PROCESS_TIMEOUT_SECONDS)


@contextlib.contextmanager
def server(command, expect_success=True):
    with process(command, expect_success) as child:
        with selectors.DefaultSelector() as selector:
            selector.register(child.stdout, selectors.EVENT_READ)
            if not selector.select(PROCESS_TIMEOUT_SECONDS):
                raise RuntimeError("Server startup timed out")
        ready, _, port = child.stdout.readline().strip().partition(" ")
        if ready != "READY" or not port.isdigit():
            raise RuntimeError("Server failed to announce readiness")
        yield port


def load_runtime():
    runtime = pathlib.Path(__file__).resolve().parents[LIB_DIRECTORY_PARENT] / "py" / "src"
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("thrift", runtime / "__init__.py",
                                                 submodule_search_locations=[str(runtime)])
    module = importlib.util.module_from_spec(spec)
    sys.modules["thrift"] = module
    spec.loader.exec_module(module)


def main():
    load_runtime()
    from thrift.Thrift import TMessageType, TType
    from thrift.protocol.TBinaryProtocol import TBinaryProtocol
    from thrift.protocol.TCompactProtocol import TCompactProtocol
    from thrift.protocol.TMultiplexedProtocol import TMultiplexedProtocol
    from thrift.transport.TSocket import TSocket
    from thrift.transport.TTransport import TFramedTransport, TMemoryBuffer

    def write_struct(protocol, name, field_name, field_id, value):
        protocol.writeStructBegin(name)
        protocol.writeFieldBegin(field_name, TType.I32, field_id)
        protocol.writeI32(value)
        protocol.writeFieldEnd()
        protocol.writeFieldStop()
        protocol.writeStructEnd()

    def read_struct(protocol, field_id):
        protocol.readStructBegin()
        if protocol.readFieldBegin()[1:] != (TType.I32, field_id):
            raise RuntimeError("Invalid field")
        value = protocol.readI32()
        protocol.readFieldEnd()
        if protocol.readFieldBegin()[1] != TType.STOP:
            raise RuntimeError("Trailing field")
        protocol.readStructEnd()
        return value

    executable = sys.argv[EXECUTABLE_ARGUMENT]
    expected_output = "".join(f"RESULT {REQUEST_VALUE + index}\n" for index in range(REQUEST_COUNT))
    for kind in ("binary", "compact"):
        codec = TBinaryProtocol if kind == "binary" else TCompactProtocol
        for multiplexed in (False, True):
            service = ["Base"] if multiplexed else []

            # Both generated C endpoints, including the framed server helper.
            with server([executable, "--server", kind, *service]) as port:
                completed = subprocess.run([executable, "--client", port, kind, *service],
                                           capture_output=True, text=True,
                                           timeout=PROCESS_TIMEOUT_SECONDS, check=True)
                if completed.stdout != expected_output:
                    raise RuntimeError(f"Unexpected C client result: {completed.stdout!r}")

            # Independent Python TFramedTransport client -> C framed server.
            with server([executable, "--server", kind, *service]) as port:
                handle = TSocket(LOOPBACK, int(port))
                handle.setTimeout(NETWORK_TIMEOUT_MILLISECONDS)
                transport = TFramedTransport(handle)
                transport.open()
                try:
                    protocol = codec(transport)
                    if multiplexed:
                        protocol = TMultiplexedProtocol(protocol, "Base")
                    for index in range(REQUEST_COUNT):
                        sequence = REQUEST_SEQUENCE + index
                        protocol.writeMessageBegin("inherited", TMessageType.CALL, sequence)
                        write_struct(protocol, "args", "value", ARGUMENT_FIELD, REQUEST_VALUE + index)
                        protocol.writeMessageEnd()
                        transport.flush()
                        if protocol.readMessageBegin() != ("inherited", TMessageType.REPLY, sequence):
                            raise RuntimeError("Invalid reply header")
                        if read_struct(protocol, SUCCESS_FIELD) != REQUEST_VALUE + index:
                            raise RuntimeError("Invalid result value")
                        protocol.readMessageEnd()
                finally:
                    transport.close()

            # Generated C client -> independent Python TFramedTransport server codec.
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
                listener.settimeout(NETWORK_TIMEOUT_SECONDS)
                listener.bind((LOOPBACK, 0))
                listener.listen(LISTEN_BACKLOG)
                port = str(listener.getsockname()[1])
                with process([executable, "--client", port, kind, *service]):
                    connection, _ = listener.accept()
                    connection.settimeout(NETWORK_TIMEOUT_SECONDS)
                    handle = TSocket()
                    handle.setHandle(connection)
                    transport = TFramedTransport(handle)
                    try:
                        protocol = codec(transport)
                        method = "Base:inherited" if multiplexed else "inherited"
                        for index in range(REQUEST_COUNT):
                            sequence = REQUEST_SEQUENCE + index
                            if protocol.readMessageBegin() != (method, TMessageType.CALL, sequence):
                                raise RuntimeError("Invalid request header")
                            value = read_struct(protocol, ARGUMENT_FIELD)
                            protocol.readMessageEnd()
                            protocol.writeMessageBegin("inherited", TMessageType.REPLY, sequence)
                            write_struct(protocol, "result", "success", SUCCESS_FIELD, value)
                            protocol.writeMessageEnd()
                            transport.flush()
                    finally:
                        transport.close()

            # An unframed client must be rejected, not misparsed.
            with server([executable, "--server", kind, *service], expect_success=False) as port:
                buffer = TMemoryBuffer()
                protocol = codec(buffer)
                protocol.writeMessageBegin("inherited", TMessageType.CALL, REQUEST_SEQUENCE)
                write_struct(protocol, "args", "value", ARGUMENT_FIELD, REQUEST_VALUE)
                protocol.writeMessageEnd()
                with socket.create_connection((LOOPBACK, int(port)), NETWORK_TIMEOUT_SECONDS) as raw:
                    try:
                        raw.sendall(buffer.getvalue())
                        reply = raw.recv(FRAME_HEADER.size)
                    except (BrokenPipeError, ConnectionResetError):
                        reply = b""  # Closing with unread request bytes may reset.
                    if reply:
                        raise RuntimeError("Framed server replied to an unframed request")

        # Serve one connection until the client closes it at a message boundary.
        for framing in ("raw", "framed"):
            def encoded_call(sequence):
                buffer = TMemoryBuffer()
                protocol = codec(buffer)
                protocol.writeMessageBegin("inherited", TMessageType.CALL, sequence)
                write_struct(protocol, "args", "value", ARGUMENT_FIELD, REQUEST_VALUE)
                protocol.writeMessageEnd()
                payload = buffer.getvalue()
                return FRAME_HEADER.pack(len(payload)) + payload if framing == "framed" else payload

            command = [executable, "--serve-until-eof", kind, framing]
            # Several calls, then a clean close: served successfully.
            with server(command) as port:
                handle = TSocket(LOOPBACK, int(port))
                handle.setTimeout(NETWORK_TIMEOUT_MILLISECONDS)
                transport = TFramedTransport(handle) if framing == "framed" else handle
                transport.open()
                try:
                    protocol = codec(transport)
                    for index in range(UNTIL_EOF_CALLS):
                        sequence = REQUEST_SEQUENCE + index
                        protocol.writeMessageBegin("inherited", TMessageType.CALL, sequence)
                        write_struct(protocol, "args", "value", ARGUMENT_FIELD, REQUEST_VALUE + index)
                        protocol.writeMessageEnd()
                        transport.flush()
                        if protocol.readMessageBegin() != ("inherited", TMessageType.REPLY, sequence):
                            raise RuntimeError("Invalid reply header")
                        if read_struct(protocol, SUCCESS_FIELD) != REQUEST_VALUE + index:
                            raise RuntimeError("Invalid result value")
                        protocol.readMessageEnd()
                finally:
                    transport.close()
            # A client that closes without any request is also a clean end.
            with server(command) as port:
                socket.create_connection((LOOPBACK, int(port)), NETWORK_TIMEOUT_SECONDS).close()
            # Closing inside a request (or inside a frame header) is an error.
            message = encoded_call(REQUEST_SEQUENCE)
            truncations = [message[:len(message) // 2]]
            if framing == "framed":
                truncations.append(message[:FRAME_HEADER.size // 2])
            if framing == "framed":
                # Two messages in one frame: the second must not be processed.
                first, second = (encoded_call(REQUEST_SEQUENCE + index)[FRAME_HEADER.size:] for index in range(2))
                with server(command, expect_success=False) as port:
                    with socket.create_connection((LOOPBACK, int(port)), NETWORK_TIMEOUT_SECONDS) as raw:
                        raw.settimeout(NETWORK_TIMEOUT_SECONDS)
                        try:
                            raw.sendall(FRAME_HEADER.pack(len(first) + len(second)) + first + second)
                            reply = raw.recv(FRAME_HEADER.size)
                        except (BrokenPipeError, ConnectionResetError):
                            reply = b""
                        if reply:
                            raise RuntimeError("Server replied to a frame with trailing data")
            for truncated in truncations:
                with server(command, expect_success=False) as port:
                    with socket.create_connection((LOOPBACK, int(port)), NETWORK_TIMEOUT_SECONDS) as raw:
                        raw.sendall(message + truncated)  # One full request, then a cut one.
                        raw.shutdown(socket.SHUT_WR)
                        raw.settimeout(NETWORK_TIMEOUT_SECONDS)
                        try:
                            while raw.recv(FRAME_HEADER.size * 64):
                                pass
                        except ConnectionResetError:
                            pass


if __name__ == "__main__":
    main()
