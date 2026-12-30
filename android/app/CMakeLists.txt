cmake_minimum_required(VERSION 3.22)
project(SnakeGame C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 6.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_library(main SHARED ../../src/main.cpp)
target_include_directories(main PRIVATE ${ANDROID_NDK}/sources/android/native_app_glue)
target_link_options(main PRIVATE -u ANativeActivity_onCreate "-Wl,-z,max-page-size=16384")
target_link_libraries(main PRIVATE raylib android log EGL GLESv2 OpenSLES)
