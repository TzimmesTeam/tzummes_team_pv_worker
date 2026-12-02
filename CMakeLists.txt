cmake_minimum_required(VERSION 3.15)
project(pv_worker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(WITH_GFLAGS      OFF CACHE BOOL "" FORCE)
set(WITH_GTEST       OFF CACHE BOOL "" FORCE)
set(WITH_UNWIND      OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        glog
        GIT_REPOSITORY https://github.com/google/glog.git
        GIT_TAG        v0.7.1
        GIT_SHALLOW    TRUE
)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glog)

add_library(lib
        src/curves/curves.cpp
        src/parser/parser.cpp
        src/parser/parser.h
        src/cf/cf.cpp
        src/cf/cf.h
        src/io/io_interface.h
        src/io/console_io.cpp
        src/io/console_io.h
        src/worker/worker.cpp
        src/worker/worker.h
)

target_include_directories(lib PUBLIC src)

target_link_libraries(lib PUBLIC glog::glog)

add_executable(app src/main.cpp)

target_link_libraries(app PRIVATE lib)