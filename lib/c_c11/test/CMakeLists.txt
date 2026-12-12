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

# Unit tests
add_executable(test_memory_transport test_memory_transport.c)
target_link_libraries(test_memory_transport PRIVATE thrift_c_99_core)

add_executable(test_util test_util.c)
target_link_libraries(test_util PRIVATE thrift_c_99_core)

# Integration test (requires both client and server)
add_executable(test_integration test_integration.c)
target_link_libraries(test_integration PRIVATE thrift_c_99_core)

# Run tests
add_executable(test_compact_protocol test_compact_protocol.c)
target_link_libraries(test_compact_protocol PRIVATE thrift_c_99_core)

add_executable(test_dispatch_processor test_dispatch_processor.c)
target_link_libraries(test_dispatch_processor PRIVATE thrift_c_99_core)

add_executable(test_protocol_decorator test_protocol_decorator.c)
target_link_libraries(test_protocol_decorator PRIVATE thrift_c_99_core)

# Run tests
add_test(NAME test_memory_transport COMMAND test_memory_transport)
add_test(NAME test_util COMMAND test_util)
add_test(NAME test_compact_protocol COMMAND test_compact_protocol)
add_test(NAME test_dispatch_processor COMMAND test_dispatch_processor)
add_test(NAME test_integration COMMAND test_integration)
add_test(NAME test_protocol_decorator COMMAND test_protocol_decorator)
