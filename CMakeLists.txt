
cmake_minimum_required(VERSION 3.20)

project(Vector_DB LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(VDB_NATIVE "Tune for the host CPU" ON)
option(VDB_SANITIZE "Enable AddressSanitizer + UBSan" OFF)
option(VDB_VEC_REPORT "Print compiler vectorization report" OFF)

include(CheckCXXCompilerFlag)

set(VDB_ARCH_FLAGS "")

if(NOT MSVC AND VDB_NATIVE)
    check_cxx_compiler_flag("-march=native" VDB_HAS_MARCH_NATIVE)
    if(VDB_HAS_MARCH_NATIVE)
        set(VDB_ARCH_FLAGS -march=native)
    else()
        check_cxx_compiler_flag("-mcpu=native" VDB_HAS_MCPU_NATIVE)
        if(VDB_HAS_MCPU_NATIVE)
            set(VDB_ARCH_FLAGS -mcpu=native)
        endif()
    endif()
elseif(MSVC AND VDB_NATIVE AND CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
    set(VDB_ARCH_FLAGS /arch:AVX2)
endif()

add_library(vdb_distance INTERFACE)

target_include_directories(vdb_distance INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(vdb_distance INTERFACE cxx_std_20)

function(vdb_configure target)
    target_link_libraries(${target} PRIVATE vdb_distance)

    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4 /fp:precise /fp:contract ${VDB_ARCH_FLAGS}
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -ffp-contract=fast ${VDB_ARCH_FLAGS}
        )

        if(VDB_VEC_REPORT)
            if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
                target_compile_options(${target} PRIVATE -fopt-info-vec-optimized)
            elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
                target_compile_options(${target} PRIVATE
                    -Rpass=loop-vectorize -Rpass=slp-vectorizer
                )
            endif()
        endif()

        if(VDB_SANITIZE)
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
            )
            target_link_options(${target} PRIVATE
                -fsanitize=address,undefined
            )
        endif()
    endif()
endfunction()

# Phase 0 tests
add_executable(test_vector_record
    tests/test_vector_record.cpp
)

add_executable(test_vector_store
    tests/test_vector_store.cpp
)

target_link_libraries(test_vector_record PRIVATE vdb_distance)
target_link_libraries(test_vector_store PRIVATE vdb_distance)

# Phase 1.2: Distance Engine
add_executable(test_distance_engine
    tests/test_distance_engine.cpp
)
vdb_configure(test_distance_engine)

add_executable(bench_distance
    bench/bench_distance.cpp
)
vdb_configure(bench_distance)

enable_testing()

add_test(NAME vector_record COMMAND test_vector_record)
add_test(NAME vector_store COMMAND test_vector_store)
set_tests_properties(vector_store PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
add_test(NAME distance_engine COMMAND test_distance_engine)
