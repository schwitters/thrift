# SPDX-License-Identifier: Apache-2.0
# A consumer project that embeds lib/c11 the way FetchContent with
# SOURCE_SUBDIR lib/c11 does, used by test_subproject.py.
cmake_minimum_required(VERSION 3.18)
project(thrift_c11_consumer LANGUAGES C)
include(CTest)
add_subdirectory("${THRIFT_C11_SOURCE_DIR}" thrift_c11)
add_executable(consumer consumer.c)
target_link_libraries(consumer PRIVATE thrift::c11)
add_test(NAME consumer_runs COMMAND consumer)
