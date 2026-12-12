# SPDX-License-Identifier: Apache-2.0
"""Rust client -> C11 daemon over a Unix-domain socket with the Compact protocol.

Models an unprivileged Rust front end (for example an MCP server) forwarding
tool calls to a privileged C11 daemon. Runs unframed and framed stacks, checks
that a framing mismatch fails cleanly on both sides instead of hanging, and that
the daemon's peer-credential policy rejects a client whose UID is not allowed.
"""
import contextlib
import os
import pathlib
import selectors
import stat
import subprocess
import sys
import tempfile

PROCESS_TIMEOUT_SECONDS = 20
DAEMON_ARGUMENT = 1
CLIENT_ARGUMENT = 2
PRIVATE_DIRECTORY_MODE = 0o700


@contextlib.contextmanager
def daemon(command):
    child = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        with selectors.DefaultSelector() as selector:
            selector.register(child.stdout, selectors.EVENT_READ)
            if not selector.select(PROCESS_TIMEOUT_SECONDS):
                raise RuntimeError("Daemon startup timed out")
        if child.stdout.readline().strip() != "READY":
            raise RuntimeError(f"Daemon failed to start: {child.stderr.read()}")
        yield child
    finally:
        if child.poll() is None:
            child.kill()
        child.communicate(timeout=PROCESS_TIMEOUT_SECONDS)


def run_pair(daemon_executable, client_executable, directory, daemon_framing, client_framing,
             allowed_uid=None):
    path = pathlib.Path(directory) / "daemon.sock"
    allowed_uid = os.geteuid() if allowed_uid is None else allowed_uid
    with daemon([daemon_executable, "--server", str(path), daemon_framing, str(allowed_uid)]) as server:
        if not stat.S_ISSOCK(path.lstat().st_mode):
            raise RuntimeError("Daemon did not create a socket")
        client = subprocess.run([client_executable, str(path), client_framing], capture_output=True,
                                text=True, timeout=PROCESS_TIMEOUT_SECONDS, check=False)
        output, errors = server.communicate(timeout=PROCESS_TIMEOUT_SECONDS)
        result = (client.returncode, client.stdout, client.stderr, server.returncode, output, errors)
    path.unlink()
    return result


def main():
    daemon_executable = sys.argv[DAEMON_ARGUMENT]
    client_executable = sys.argv[CLIENT_ARGUMENT]
    # The daemon's socket lives in a directory only the test user can enter; a
    # real deployment controls access the same way (directory mode and group).
    with tempfile.TemporaryDirectory(prefix="thrift-bridge-", dir="/tmp") as directory:
        pathlib.Path(directory).chmod(PRIVATE_DIRECTORY_MODE)
        for framing in ("buffered", "framed"):
            client_code, client_out, client_err, daemon_code, daemon_out, daemon_err = run_pair(
                daemon_executable, client_executable, directory, framing, framing)
            if client_code or client_out.strip() != "OK":
                raise RuntimeError(f"{framing}: Rust client failed: {client_out} {client_err}")
            if daemon_code or daemon_out.strip() != "CANCELLED 77":
                raise RuntimeError(f"{framing}: C11 daemon failed: {daemon_out} {daemon_err}")

        # Mismatched transport stacks must fail on both sides, not misparse or hang.
        for daemon_framing, client_framing in (("buffered", "framed"), ("framed", "buffered")):
            client_code, _, _, daemon_code, _, _ = run_pair(
                daemon_executable, client_executable, directory, daemon_framing, client_framing)
            if not client_code or not daemon_code:
                raise RuntimeError(f"daemon {daemon_framing} / client {client_framing}: mismatch accepted")

        # A peer whose UID the daemon does not allow is closed before any request.
        client_code, _, _, daemon_code, daemon_out, daemon_err = run_pair(
            daemon_executable, client_executable, directory, "framed", "framed", os.geteuid() + 1)
        if not client_code:
            raise RuntimeError("Rust client succeeded against a daemon that denies its UID")
        if daemon_code or daemon_out.strip() != "DENIED" or "peer_rejected" not in daemon_err:
            raise RuntimeError(f"Daemon did not reject the peer: {daemon_out} {daemon_err}")


if __name__ == "__main__":
    main()
