# SPDX-License-Identifier: Apache-2.0
# Verification beyond the functional tests, enabled with THRIFT_C11_VERIFY=ON.
# Memory errors are only detected in sanitizer builds (THRIFT_C11_SANITIZERS=ON).
set(THRIFT_C11_FUZZ_ITERATIONS 200000 CACHE STRING "Mutations processed by thrift_c11_verify_fuzz")

if(TARGET thrift_c11_test_types)
    add_executable(thrift_c11_fuzz_dispatch fuzz_dispatch.c)
    target_link_libraries(thrift_c11_fuzz_dispatch PRIVATE thrift_c11_test_types)
    thrift_c11_warnings(thrift_c11_fuzz_dispatch)
    add_test(NAME thrift_c11_verify_fuzz COMMAND thrift_c11_fuzz_dispatch ${THRIFT_C11_FUZZ_ITERATIONS})
    set_tests_properties(thrift_c11_verify_fuzz PROPERTIES TIMEOUT 600 LABELS c11_verify)

    # --wrap is a GNU ld / lld feature; it redirects the allocator calls of the
    # statically linked runtime and generated code to the injecting wrappers.
    if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_executable(thrift_c11_alloc_failures alloc_failures.c)
        target_link_libraries(thrift_c11_alloc_failures PRIVATE thrift_c11_test_types)
        target_link_options(thrift_c11_alloc_failures PRIVATE
            "LINKER:--wrap=malloc" "LINKER:--wrap=calloc" "LINKER:--wrap=realloc")
        thrift_c11_warnings(thrift_c11_alloc_failures)
        add_test(NAME thrift_c11_verify_alloc_failures COMMAND thrift_c11_alloc_failures)
        set_tests_properties(thrift_c11_verify_alloc_failures PROPERTIES TIMEOUT 300 LABELS c11_verify)
    endif()
else()
    message(STATUS "C11 fuzz and allocation-failure verification disabled: set THRIFT_C11_COMPILER")
endif()

find_program(CBMC_EXECUTABLE cbmc)
if(CBMC_EXECUTABLE)
    set(c11_source "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
    foreach(harness alloc buffer list map bytes)
        add_test(NAME thrift_c11_verify_cbmc_${harness} COMMAND "${CBMC_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/cbmc_alloc.c" "${c11_source}/thrift/c11/thrift.c"
            "${c11_source}/thrift/c11/transport/thrift_buffer.c"
            -I "${c11_source}" -I "${c11_source}/thrift/c11/transport"
            --function harness_${harness} --unwind 14 --unwinding-assertions
            --malloc-may-fail --malloc-fail-null --bounds-check --pointer-check
            --pointer-overflow-check --signed-overflow-check --div-by-zero-check --memory-leak-check)
        set_tests_properties(thrift_c11_verify_cbmc_${harness} PROPERTIES TIMEOUT 900 LABELS c11_verify)
    endforeach()
else()
    message(STATUS "C11 model checking disabled: cbmc not found")
endif()
