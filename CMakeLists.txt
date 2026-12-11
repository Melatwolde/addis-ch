cmake_minimum_required(VERSION 3.20)

project(AddisCH VERSION 0.1.0 LANGUAGES CXX)

option(ADDIS_CH_BUILD_TESTS "Build AddisCH unit tests" ON)
option(ADDIS_CH_ENABLE_PROFILING "Keep frame pointers and debug symbols for perf/cachegrind" OFF)

find_package(Threads REQUIRED)

add_library(addis_ch
    src/astar.cpp
    src/contraction_hierarchies.cpp
    src/dijkstra.cpp
    src/graph.cpp
    src/osm_loader.cpp
    src/query_server.cpp
)

target_include_directories(addis_ch
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(addis_ch PUBLIC cxx_std_20)
target_link_libraries(addis_ch PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(addis_ch PRIVATE /W4 $<$<CONFIG:Debug>:/WX>)
else()
    target_compile_options(addis_ch PRIVATE -Wall -Wextra -Wpedantic $<$<CONFIG:Debug>:-Werror>)
    target_compile_options(addis_ch PRIVATE $<$<CONFIG:Release>:-O3;-march=native>)
endif()

if(ADDIS_CH_ENABLE_PROFILING AND NOT MSVC)
    # Preserve stack traces in optimized profiles; frame pointers make perf
    # call graphs dependable and do not affect routing correctness.
    target_compile_options(addis_ch PRIVATE -g -fno-omit-frame-pointer)
endif()

add_executable(addis_ch_benchmark tools/generate_random_queries.cpp)
target_link_libraries(addis_ch_benchmark PRIVATE addis_ch)
target_compile_features(addis_ch_benchmark PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(addis_ch_benchmark PRIVATE /W4)
else()
    target_compile_options(addis_ch_benchmark PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(addis_ch_benchmark PRIVATE $<$<CONFIG:Release>:-O3;-march=native>)
endif()

if(ADDIS_CH_BUILD_TESTS)
    include(CTest)
    include(FetchContent)

    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        # GoogleTest is the only test dependency.  FetchContent keeps the
        # production library dependency-free while making tests reproducible.
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(addis_ch_tests
        tests/test_graph.cpp
        tests/test_dijkstra.cpp
        tests/test_astar.cpp
        tests/test_ch_correctness.cpp
        tests/test_query_server.cpp
    )
    target_link_libraries(addis_ch_tests PRIVATE addis_ch GTest::gtest_main)
    target_compile_options(addis_ch_tests PRIVATE
        $<$<AND:$<NOT:$<CXX_COMPILER_ID:MSVC>>,$<CONFIG:Debug>>:-Werror>
    )
    include(GoogleTest)
    gtest_discover_tests(addis_ch_tests)
endif()
