# SPDX-License-Identifier: Apache-2.0
"""An embedding project inherits BUILD_TESTING but gets no lib/c11 tests by default."""
import pathlib
import re
import subprocess
import sys
import tempfile

CMAKE_ARGUMENT = 1
CTEST_ARGUMENT = 2
PROCESS_TIMEOUT_SECONDS = 120


def registered_tests(cmake, ctest, build, *options):
    source = pathlib.Path(__file__).resolve().parent / "subproject"
    library = source.parent.parent
    subprocess.run([cmake, "-S", str(source), "-B", str(build), f"-DTHRIFT_C11_SOURCE_DIR={library}",
                    *options], check=True, capture_output=True, text=True, timeout=PROCESS_TIMEOUT_SECONDS)
    listing = subprocess.run([ctest, "-N", "--test-dir", str(build)], check=True, capture_output=True,
                             text=True, timeout=PROCESS_TIMEOUT_SECONDS).stdout
    return re.findall(r"Test\s+#\d+: (\S+)", listing)


def main():
    cmake, ctest = sys.argv[CMAKE_ARGUMENT], sys.argv[CTEST_ARGUMENT]
    with tempfile.TemporaryDirectory(prefix="thrift-c11-subproject-") as directory:
        build = pathlib.Path(directory)
        tests = registered_tests(cmake, ctest, build)
        if tests != ["consumer_runs"]:
            raise RuntimeError(f"Embedded lib/c11 registered tests by default: {tests}")
        tests = registered_tests(cmake, ctest, build, "-DTHRIFT_C11_TESTS=ON")
        if "thrift_c11_runtime" not in tests or "consumer_runs" not in tests:
            raise RuntimeError(f"THRIFT_C11_TESTS=ON did not register the runtime tests: {tests}")


if __name__ == "__main__":
    main()
