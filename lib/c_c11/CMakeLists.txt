#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements. See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership. The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License. You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied. See the License for the
# specific language governing permissions and limitations
# under the License.
#

cmake_minimum_required(VERSION 3.14)
project(thrift_c_99 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Prefer position-independent code by default
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Core library — zero external dependencies
set(thrift_c_99_SOURCES
    src/thrift/c_c11/thrift_util.c
    src/thrift/c_c11/thrift_struct.c
    src/thrift/c_c11/thrift_configuration.c
    src/thrift/c_c11/thrift_application_exception.c
    src/thrift/c_c11/transport/thrift_server_transport.c
    src/thrift/c_c11/transport/thrift_transport.c
    src/thrift/c_c11/transport/thrift_transport_memory.c
    src/thrift/c_c11/transport/thrift_transport_buffered.c
    src/thrift/c_c11/transport/thrift_transport_framed.c
    src/thrift/c_c11/transport/thrift_transport_socket.c
    src/thrift/c_c11/transport/thrift_transport_server_socket.c
    src/thrift/c_c11/transport/thrift_transport_fd.c
    src/thrift/c_c11/transport/thrift_transport_zlib.c
    src/thrift/c_c11/transport/thrift_transport_ssl_socket.c
    src/thrift/c_c11/protocol/thrift_protocol.c
    src/thrift/c_c11/protocol/thrift_protocol_binary.c
    src/thrift/c_c11/protocol/thrift_protocol_compact.c
    src/thrift/c_c11/protocol/thrift_protocol_decorator.c
    src/thrift/c_c11/protocol/thrift_protocol_multiplexed.c
    src/thrift/c_c11/protocol/thrift_protocol_stored_message.c
    src/thrift/c_c11/processor/thrift_processor.c
    src/thrift/c_c11/processor/thrift_dispatch_processor.c
    src/thrift/c_c11/processor/thrift_multiplexed_processor.c
    src/thrift/c_c11/server/thrift_server.c
    src/thrift/c_c11/server/thrift_simple_server.c
)

add_library(thrift_c_99_core ${thrift_c_99_SOURCES})
target_include_directories(thrift_c_99_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:include>
)
if(MSVC)
    target_compile_options(thrift_c_99_core PRIVATE /W4 /WX)
else()
    target_compile_options(thrift_c_99_core PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

# Shared library alias
add_library(thrift_c_99 ALIAS thrift_c_99_core)

# Optional: zlib for thrift_transport_zlib
find_package(ZLIB)
if(ZLIB_FOUND)
    target_link_libraries(thrift_c_99_core PRIVATE ZLIB::ZLIB)
endif()

# Optional: OpenSSL for thrift_transport_ssl_socket
find_package(OpenSSL)
if(OPENSSL_FOUND)
    target_link_libraries(thrift_c_99_core PRIVATE OpenSSL::SSL OpenSSL::Crypto)
endif()

# Optional: platform-specific link libraries (sockets on Windows)
if(WIN32)
    target_link_libraries(thrift_c_99_core PRIVATE ws2_32 mswsock)
endif()

install(TARGETS thrift_c_99_core
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
install(DIRECTORY src/thrift/c_c11
    DESTINATION include/thrift/c_c11
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "protocol" EXCLUDE
        PATTERN "transport" EXCLUDE
        PATTERN "server" EXCLUDE
        PATTERN "processor" EXCLUDE
)
install(DIRECTORY src/thrift/c_c11/protocol
    DESTINATION include/thrift/c_c11
    FILES_MATCHING PATTERN "*.h"
)
install(DIRECTORY src/thrift/c_c11/transport
    DESTINATION include/thrift/c_c11
    FILES_MATCHING PATTERN "*.h"
)
install(DIRECTORY src/thrift/c_c11/server
    DESTINATION include/thrift/c_c11
    FILES_MATCHING PATTERN "*.h"
)
install(DIRECTORY src/thrift/c_c11/processor
    DESTINATION include/thrift/c_c11
    FILES_MATCHING PATTERN "*.h"
)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()
