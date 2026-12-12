# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.

cmake_minimum_required(VERSION 3.14)
project(thrift_c_c11_test C)
set(CMAKE_C_STANDARD 11)
enable_testing()

# --- Find the c_c11 library ---
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." REALPATH)

if(DEFINED THRIFT_C_C11_ROOT)
    set(CMAKE_PREFIX_PATH "${THRIFT_C_C11_ROOT}")
else()
    set(CMAKE_PREFIX_PATH
        "${REPO_ROOT}/lib/c_c11/build"
        "${REPO_ROOT}/lib/c_c11"
    )
endif()

find_library(THRIFT_C_C11_LIB NAMES thrift_c_99_core PATHS ${CMAKE_PREFIX_PATH} REQUIRED)
find_path(THRIFT_C_C11_INCLUDE_DIR thrift/c_c11/thrift.h
    PATHS ${CMAKE_PREFIX_PATH} PATH_SUFFIXES src REQUIRED)
message(STATUS "c_c11 library: ${THRIFT_C_C11_LIB}")
message(STATUS "c_c11 includes: ${THRIFT_C_C11_INCLUDE_DIR}")

# --- Find the Thrift compiler ---
if(DEFINED THRIFT_COMPILER)
    set(THRIFT_COMPILER_BIN "${THRIFT_COMPILER}")
else()
    find_program(THRIFT_COMPILER_BIN thrift
        PATHS "${REPO_ROOT}/compiler/cpp/build/bin" NO_DEFAULT_PATH)
endif()
message(STATUS "Thrift compiler: ${THRIFT_COMPILER_BIN}")

# --- Generate C11 code from ThriftTest.thrift ---
set(THRIFT_TEST_OUT "${CMAKE_CURRENT_BINARY_DIR}/gen-c_c11")
file(MAKE_DIRECTORY "${THRIFT_TEST_OUT}")

set(THRIFT_TEST_SRCS
    "${THRIFT_TEST_OUT}/ThriftTest.c"
    "${THRIFT_TEST_OUT}/EnumTest.c"
    "${THRIFT_TEST_OUT}/SmallTest.c"
    "${THRIFT_TEST_OUT}/AnnotationTest.c"
)

add_custom_command(
    OUTPUT ${THRIFT_TEST_SRCS}
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${REPO_ROOT}/gen-c_c11" "${THRIFT_TEST_OUT}"
    DEPENDS "${REPO_ROOT}/gen-c_c11/ThriftTest.c"
            "${REPO_ROOT}/gen-c_c11/ThriftTest.h"
            "${REPO_ROOT}/gen-c_c11/EnumTest.c"
            "${REPO_ROOT}/gen-c_c11/EnumTest.h"
            "${REPO_ROOT}/gen-c_c11/SmallTest.c"
            "${REPO_ROOT}/gen-c_c11/SmallTest.h"
            "${REPO_ROOT}/gen-c_c11/AnnotationTest.c"
            "${REPO_ROOT}/gen-c_c11/AnnotationTest.h"
    COMMENT "Copying generated c_c11 code"
)

add_custom_target(thrift_c_c11_test_gen DEPENDS ${THRIFT_TEST_SRCS})

# --- Library: generated code + handler implementations ---
add_library(crosstestgcc_c11
    "${THRIFT_TEST_OUT}/ThriftTest.c"
    src/thrift_test_handler.c
)
target_include_directories(crosstestgcc_c11 PRIVATE
    "${THRIFT_C_C11_INCLUDE_DIR}"
    "${THRIFT_TEST_OUT}"
)
target_link_libraries(crosstestgcc_c11 PRIVATE "${THRIFT_C_C11_LIB}")
add_dependencies(crosstestgcc_c11 thrift_c_c11_test_gen)

# --- Test server ---
add_executable(test_c_c11_server
    src/test_c_c11_server.c
    src/thrift_test_handler.c
    "${THRIFT_TEST_OUT}/ThriftTest.c"
)
target_include_directories(test_c_c11_server PRIVATE
    "${THRIFT_C_C11_INCLUDE_DIR}"
    "${THRIFT_TEST_OUT}"
)
target_link_libraries(test_c_c11_server PRIVATE "${THRIFT_C_C11_LIB}" m)
add_dependencies(test_c_c11_server thrift_c_c11_test_gen)

# --- Test client ---
add_executable(test_c_c11_client
    src/test_c_c11_client.c
)
target_include_directories(test_c_c11_client PRIVATE
    "${THRIFT_C_C11_INCLUDE_DIR}"
    "${THRIFT_TEST_OUT}"
)
target_link_libraries(test_c_c11_client PRIVATE "${THRIFT_C_C11_LIB}" m)
add_dependencies(test_c_c11_client thrift_c_c11_test_gen)

# --- Unit tests ---
add_executable(test_c_c11_generated
    src/test_c_c11_generated.c
    src/thrift_test_handler.c
    "${THRIFT_TEST_OUT}/ThriftTest.c"
)
target_include_directories(test_c_c11_generated PRIVATE
    "${THRIFT_C_C11_INCLUDE_DIR}"
    "${THRIFT_TEST_OUT}"
)
target_link_libraries(test_c_c11_generated PRIVATE "${THRIFT_C_C11_LIB}" m)
add_dependencies(test_c_c11_generated thrift_c_c11_test_gen)
add_test(NAME test_c_c11_generated COMMAND test_c_c11_generated)
