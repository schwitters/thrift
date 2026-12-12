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
project(thrift_c_c11_showcase C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." REALPATH)

find_library(THRIFT_C_C11_CORE_LIB NAMES thrift_c_99_core
             PATHS "${REPO_ROOT}/lib/c_c11/build")
find_path(THRIFT_C_C11_INCLUDE_DIR thrift/c_c11/thrift.h
          PATHS "${REPO_ROOT}/lib/c_c11/build/src"
                "${REPO_ROOT}/lib/c_c11/src")
if(NOT THRIFT_C_C11_CORE_LIB OR NOT THRIFT_C_C11_INCLUDE_DIR)
    message(FATAL_ERROR
        "c_c11 library not found. Build lib/c_c11 first:\n"
        "  cd lib/c_c11/build && cmake .. && make")
endif()

# Include directory for generated C11 code
set(THRIFT_GEN_C_C11 "${CMAKE_CURRENT_LIST_DIR}/../gen-c_c11")

add_executable(showcase showcase.c "${THRIFT_GEN_C_C11}/Showcase.c")
target_include_directories(showcase PRIVATE
    "${THRIFT_C_C11_INCLUDE_DIR}"
    "${THRIFT_GEN_C_C11}"
)
target_link_libraries(showcase PRIVATE "${THRIFT_C_C11_CORE_LIB}" pthread)
add_test(NAME showcase_test COMMAND showcase --server --run-client)
