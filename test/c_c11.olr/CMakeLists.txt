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
project(thrift_c_c11_tests C)
set(CMAKE_C_STANDARD 11)
enable_testing()

# Find the c_c11 library — try build tree first, then install tree
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." REALPATH)
if(DEFINED THRIFT_C_C11_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${THRIFT_C_C11_ROOT}")
else()
    # Building alongside lib/c_c11: look in sibling directories
    list(APPEND CMAKE_PREFIX_PATH
        "${REPO_ROOT}/lib/c_c11/build"
        "${REPO_ROOT}/lib/c_c11"
    )
endif()

message(STATUS "REPO_ROOT=${REPO_ROOT}")
message(STATUS "CMAKE_SOURCE_DIR=${CMAKE_SOURCE_DIR}")
message(STATUS "CMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}")

find_library(THRIFT_C_C11_CORE_LIB NAMES thrift_c_99_core thrift_c_99 PATHS ${CMAKE_PREFIX_PATH})
message(STATUS "THRIFT_C_C11_CORE_LIB=${THRIFT_C_C11_CORE_LIB}")

find_path(THRIFT_C_C11_INCLUDE_DIR thrift/c_c11/thrift.h PATHS ${CMAKE_PREFIX_PATH} PATH_SUFFIXES src)
message(STATUS "THRIFT_C_C11_INCLUDE_DIR=${THRIFT_C_C11_INCLUDE_DIR}")

if(NOT THRIFT_C_C11_CORE_LIB OR NOT THRIFT_C_C11_INCLUDE_DIR)
    message(FATAL_ERROR "Cannot find c_c11 library. Set THRIFT_C_C11_ROOT or build from lib/c_c11/build")
endif()

# --- Find the Thrift compiler ---
if(DEFINED THRIFT_COMPILER)
    set(THRIFT_C_COMPILER "${THRIFT_COMPILER}")
else()
    find_program(THRIFT_C_COMPILER thrift PATHS
        "${REPO_ROOT}/compiler/cpp/build/bin"
        NO_DEFAULT_PATH
    )
endif()
message(STATUS "THRIFT_C_COMPILER=${THRIFT_C_COMPILER}")

# --- Generate C++ and C11 code from Showcase.thrift ---
if(THRIFT_C_COMPILER)
    set(THRIFT_SHOWCASE_OUT "${CMAKE_CURRENT_BINARY_DIR}/gen-c_c11")
    set(THRIFT_CPP_OUT "${CMAKE_CURRENT_BINARY_DIR}/gen-cpp")
    file(MAKE_DIRECTORY "${THRIFT_SHOWCASE_OUT}" "${THRIFT_CPP_OUT}")

    add_custom_command(
        OUTPUT
            "${THRIFT_SHOWCASE_OUT}/Showcase.h"
            "${THRIFT_SHOWCASE_OUT}/Showcase.c"
            "${THRIFT_CPP_OUT}/Showcase_types.h"
            "${THRIFT_CPP_OUT}/Showcase_types.cpp"
            "${THRIFT_CPP_OUT}/EchoService.h"
            "${THRIFT_CPP_OUT}/EchoService.cpp"
            "${THRIFT_CPP_OUT}/StatsService.h"
            "${THRIFT_CPP_OUT}/StatsService.cpp"
        COMMAND ${THRIFT_C_COMPILER} --gen c_c11 -o . Showcase.thrift
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            OUTPUT_DIR "${THRIFT_SHOWCASE_OUT}"
        COMMAND ${THRIFT_C_COMPILER} --gen cpp -o . Showcase.thrift
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            OUTPUT_DIR "${THRIFT_CPP_OUT}"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Showcase.thrift"
        COMMENT "Generating C++ and C11 code from Showcase.thrift"
    )

    add_custom_target(thrift_showcase_generate DEPENDS
        "${THRIFT_SHOWCASE_OUT}/Showcase.h"
        "${THRIFT_SHOWCASE_OUT}/Showcase.c"
        "${THRIFT_CPP_OUT}/Showcase_types.h"
        "${THRIFT_CPP_OUT}/Showcase_types.cpp"
        "${THRIFT_CPP_OUT}/EchoService.h"
        "${THRIFT_CPP_OUT}/EchoService.cpp"
        "${THRIFT_CPP_OUT}/StatsService.h"
        "${THRIFT_CPP_OUT}/StatsService.cpp"
    )
endif()

# --- Unit tests (memory transport round-trips) ---
add_executable(test_c_c11_basic src/test_c_c11_basic.c)
target_include_directories(test_c_c11_basic PRIVATE "${THRIFT_C_C11_INCLUDE_DIR}")
target_link_libraries(test_c_c11_basic PRIVATE "${THRIFT_C_C11_CORE_LIB}")
add_test(NAME test_c_c11_basic COMMAND test_c_c11_basic)

# --- Client/server integration tests ---
add_executable(test_c_c11_integration src/test_c_c11_integration.c)
target_include_directories(test_c_c11_integration PRIVATE "${THRIFT_C_C11_INCLUDE_DIR}")
target_link_libraries(test_c_c11_integration PRIVATE "${THRIFT_C_C11_CORE_LIB}")
add_test(NAME test_c_c11_integration COMMAND test_c_c11_integration)

# --- Generated code roundtrip tests ---
add_executable(test_c_c11_generated src/test_c_c11_generated.c gen-c_c11/ThriftTest.c src/handler_stubs.c)
target_include_directories(test_c_c11_generated PRIVATE "${THRIFT_C_C11_INCLUDE_DIR}" gen-c_c11)
target_link_libraries(test_c_c11_generated PRIVATE "${THRIFT_C_C11_CORE_LIB}" m)
add_test(NAME test_c_c11_generated COMMAND test_c_c11_generated)

# --- Binary protocol interoperability tests ---
add_executable(test_c_c11_interop src/test_c_c11_interop.c)
target_include_directories(test_c_c11_interop PRIVATE "${THRIFT_C_C11_INCLUDE_DIR}")
target_link_libraries(test_c_c11_interop PRIVATE "${THRIFT_C_C11_CORE_LIB}" m)
add_test(NAME test_c_c11_interop COMMAND test_c_c11_interop)

# --- Showcase: compact protocol + multiplexed services via Unix socket ---
add_subdirectory(showcase)
