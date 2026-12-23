 cmake_minimum_required(VERSION 4.4)

project(games_framework VERSION 0.0.1 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "${PROJECT_NAME} builds on Windows only, as its platform layer uses Win32, WGL and WASAPI")
endif()

# Before the folders, so ctest finds their tests.
enable_testing()

add_subdirectory(code)
add_subdirectory(modules)
add_subdirectory(tests)
