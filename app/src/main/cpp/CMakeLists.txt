cmake_minimum_required(VERSION 3.22.1)
project(bsmod)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Dobby: inline hooking for Android ARM/ARM64.
# Pin to a known-good commit tag for reproducible builds.
FetchContent_Declare(
  dobby
  GIT_REPOSITORY https://github.com/jmpews/Dobby.git
  GIT_TAG        master
)
set(DOBBY_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(dobby)

add_library(bsmod SHARED
  main.cpp
  Features.cpp
  Il2Cpp.cpp
)

target_include_directories(bsmod PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(bsmod dobby log)
