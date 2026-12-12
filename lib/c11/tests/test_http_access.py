# SPDX-License-Identifier: Apache-2.0
"""Access policy of the HTTP and WebSocket servers: Origin, Host, media type, authentication."""
import contextlib
import http.client
import socket
import subprocess
import sys

EXECUTABLE_ARGUMENT = 1
PROCESS_TIMEOUT_SECONDS = 20
NETWORK_TIMEOUT_SECONDS = 5
LOOPBACK = "127.0.0.1"
ADMIN = "https://admin.example"
EVIL = "https://evil.example"
TOKEN = "Bearer secret-token"
THRIFT = "application/x-thrift"
# Versioned Binary CALL "x", sequence 1, empty argument struct.
CALL = bytes.fromhex("80010001" "00000001" "78" "00000001" "00")
OK, NO_CONTENT, BAD_REQUEST, UNAUTHORIZED, FORBIDDEN, UNSUPPORTED = 200, 204, 400, 401, 403, 415
SWITCHING = 101


@contextlib.contextmanager
def server(executable, mode):
    child = subprocess.Popen([executable, mode], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, text=True)
    try:
        ready, http_port, websocket_port = child.stdout.readline().split()
        if ready != "READY":
            raise RuntimeError("Server failed to start")
        yield int(http_port), int(websocket_port)
        child.stdin.close()
        if child.wait(timeout=PROCESS_TIMEOUT_SECONDS):
            raise RuntimeError(f"Server failed: {child.stderr.read()}")
    finally:
        if child.poll() is None:
            child.kill()
        child.wait(timeout=PROCESS_TIMEOUT_SECONDS)


def request(port, method="POST", headers=None, body=CALL, host=None):
    """Send one raw request so duplicate headers and a custom Host are possible."""
    lines = [f"{method} /rpc HTTP/1.1", f"Host: {host or f'{LOOPBACK}:{port}'}", "Connection: close"]
    if method == "POST":
        lines.append(f"Content-Length: {len(body)}")
    lines += [f"{name}: {value}" for name, value in (headers or [])]
    with socket.create_connection((LOOPBACK, port), NETWORK_TIMEOUT_SECONDS) as connection:
        connection.sendall("\r\n".join(lines).encode() + b"\r\n\r\n" + (body if method == "POST" else b""))
        response = http.client.HTTPResponse(connection)
        response.begin()
        return response.status, {name.lower(): value for name, value in response.getheaders()}, response.read()


def upgrade(port, headers=None):
    lines = ["GET /rpc HTTP/1.1", f"Host: {LOOPBACK}:{port}", "Upgrade: websocket", "Connection: Upgrade",
             "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==", "Sec-WebSocket-Version: 13"]
    lines += [f"{name}: {value}" for name, value in (headers or [])]
    with socket.create_connection((LOOPBACK, port), NETWORK_TIMEOUT_SECONDS) as connection:
        connection.settimeout(NETWORK_TIMEOUT_SECONDS)
        connection.sendall("\r\n".join(lines).encode() + b"\r\n\r\n")
        status_line = connection.makefile("rb").readline().split()
        return int(status_line[1])


def expect(actual, expected, what):
    if actual != expected:
        raise RuntimeError(f"{what}: expected {expected}, got {actual}")


def main():
    executable = sys.argv[EXECUTABLE_ARGUMENT]
    thrift = [("Content-Type", THRIFT)]

    # No policy: non-browser clients work, anything a browser could send cross-site is refused.
    with server(executable, "default") as (port, websocket):
        status, headers, body = request(port, headers=thrift)
        expect(status, OK, "plain Thrift POST")
        if "access-control-allow-origin" in headers or not body:
            raise RuntimeError("Unexpected CORS header or empty reply without Origin")
        expect(request(port, headers=[("Content-Type", THRIFT + "; charset=binary")])[0], OK, "media type parameter")
        expect(request(port, headers=[("Content-Type", "text/plain")])[0], UNSUPPORTED, "simple media type")
        expect(request(port, headers=[])[0], UNSUPPORTED, "missing media type")
        expect(request(port, headers=thrift + [("Origin", EVIL)])[0], FORBIDDEN, "foreign Origin")
        expect(request(port, headers=thrift + [("Origin", "null")])[0], FORBIDDEN, "null Origin")
        expect(request(port, "OPTIONS", [("Origin", EVIL), ("Access-Control-Request-Method", "POST")])[0],
               FORBIDDEN, "foreign preflight")
        expect(request(port, "OPTIONS")[0], 405, "OPTIONS without Origin")
        expect(request(port, headers=thrift + [("Origin", EVIL), ("Origin", EVIL)])[0], BAD_REQUEST, "repeated Origin")
        if websocket:
            expect(upgrade(websocket), SWITCHING, "upgrade without Origin")
            expect(upgrade(websocket, [("Origin", EVIL)]), FORBIDDEN, "cross-site WebSocket")

    # Allowed origin plus authentication.
    with server(executable, "policy") as (port, websocket):
        status, headers, _ = request(port, headers=thrift + [("Origin", ADMIN), ("Authorization", TOKEN)])
        expect(status, OK, "allowed Origin with token")
        expect(headers.get("access-control-allow-origin"), ADMIN, "CORS allow header")
        expect(headers.get("vary"), "Origin", "Vary header")
        expect(request(port, headers=thrift + [("Origin", ADMIN.upper()), ("Authorization", TOKEN)])[0], OK,
               "Origin compared case-insensitively")
        expect(request(port, headers=thrift + [("Authorization", TOKEN)])[0], OK, "non-browser client with token")
        expect(request(port, headers=thrift + [("Origin", ADMIN)])[0], UNAUTHORIZED, "missing token")
        expect(request(port, headers=thrift + [("Origin", ADMIN), ("Authorization", "Bearer wrong")])[0],
               UNAUTHORIZED, "wrong token")
        expect(request(port, headers=thrift + [("Authorization", TOKEN), ("Authorization", TOKEN)])[0],
               BAD_REQUEST, "repeated Authorization")
        expect(request(port, headers=thrift + [("Origin", EVIL), ("Authorization", TOKEN)])[0], FORBIDDEN,
               "foreign Origin with valid token")
        expect(request(port, headers=thrift + [("Origin", ADMIN + ".evil.example"), ("Authorization", TOKEN)])[0],
               FORBIDDEN, "Origin with allowed prefix")
        status, headers, _ = request(port, "OPTIONS", [("Origin", ADMIN), ("Access-Control-Request-Method", "POST")])
        expect(status, NO_CONTENT, "preflight for allowed Origin")
        expect(headers.get("access-control-allow-origin"), ADMIN, "preflight allow origin")
        expect(headers.get("access-control-allow-methods"), "POST", "preflight allow methods")
        if websocket:
            expect(upgrade(websocket, [("Origin", ADMIN), ("Authorization", TOKEN)]), SWITCHING, "authorized upgrade")
            expect(upgrade(websocket, [("Origin", ADMIN)]), UNAUTHORIZED, "upgrade without token")
            expect(upgrade(websocket, [("Origin", EVIL), ("Authorization", TOKEN)]), FORBIDDEN, "foreign upgrade")

    # Host allow-list (DNS rebinding defence for requests without Origin).
    with server(executable, "hosts") as (port, websocket):
        expect(request(port, headers=thrift, host="thrift.test")[0], OK, "allowed Host")
        expect(request(port, headers=thrift, host="THRIFT.test")[0], OK, "Host compared case-insensitively")
        expect(request(port, headers=thrift)[0], FORBIDDEN, "numeric Host not listed")
        expect(request(port, headers=thrift, host="rebind.evil.example")[0], FORBIDDEN, "foreign Host")
        if websocket:
            expect(upgrade(websocket), FORBIDDEN, "upgrade with unlisted Host")

    # Browser-only server.
    with server(executable, "browser") as (port, websocket):
        expect(request(port, headers=thrift + [("Origin", ADMIN)])[0], OK, "allowed Origin")
        expect(request(port, headers=thrift)[0], FORBIDDEN, "missing required Origin")
        if websocket:
            expect(upgrade(websocket, [("Origin", ADMIN)]), SWITCHING, "browser upgrade")
            expect(upgrade(websocket), FORBIDDEN, "upgrade without required Origin")


if __name__ == "__main__":
    main()
