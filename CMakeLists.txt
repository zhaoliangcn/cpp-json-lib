cmake_minimum_required(VERSION 3.14)
project(atom_json VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ── Library ────────────────────────────────────────────────────────────
add_library(atom_json
    src/value.cpp
    src/parser.cpp
    src/serializer.cpp
)

target_include_directories(atom_json
    PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
)
target_compile_features(atom_json PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(atom_json PRIVATE /W4 /utf-8)
else()
    target_compile_options(atom_json PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ── Tests ──────────────────────────────────────────────────────────────
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()

    find_package(Threads QUIET)

    add_executable(json_test
        tests/test_json.cpp
    )
    target_link_libraries(json_test PRIVATE atom_json ${CMAKE_THREAD_LIBS_INIT})
    target_compile_options(json_test PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
    )
    add_test(NAME json_test COMMAND json_test)
endif()

# ── Benchmark ──────────────────────────────────────────────────────────
option(BUILD_BENCHMARK "Build benchmark" ON)
if(BUILD_BENCHMARK)
    add_executable(json_benchmark
        benchmark/benchmark.cpp
    )
    target_link_libraries(json_benchmark PRIVATE atom_json)
    target_compile_options(json_benchmark PRIVATE -O3 -march=native)
endif()
