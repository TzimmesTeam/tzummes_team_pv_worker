cmake_minimum_required(VERSION 3.15)
project(pv_worker VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
            "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG" CACHE STRING "" FORCE)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
            -Wall -Wextra -Wpedantic
            $<$<CONFIG:Release>:-march=native>
            $<$<CONFIG:Release>:-fno-math-errno>
            $<$<CONFIG:Release>:-fno-trapping-math>
    )
endif()

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
endif()

include(FetchContent)

set(WITH_GFLAGS      OFF CACHE BOOL "" FORCE)
set(WITH_GTEST       OFF CACHE BOOL "" FORCE)
set(WITH_UNWIND      OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING    OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        glog
        GIT_REPOSITORY https://github.com/google/glog.git
        GIT_TAG        v0.7.1
        GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glog)

add_library(lib STATIC
        src/curves/curves.cpp
        src/parser/parser.cpp
        src/cf/cf.cpp
        src/io/console_io.cpp
        src/worker/worker.cpp
)
target_include_directories(lib PUBLIC src)
target_link_libraries(lib PUBLIC glog::glog)

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE lib)

option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_executable(tests tests/test.cpp)
    target_link_libraries(tests PRIVATE lib GTest::gtest_main)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(tests PRIVATE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined>
                $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
        )
        target_link_options(tests PRIVATE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        )
    endif()

    include(GoogleTest)
    gtest_discover_tests(tests)
endif()

install(TARGETS app RUNTIME DESTINATION bin)