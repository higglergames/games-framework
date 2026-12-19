          cmake_minimum_required(VERSION 3.28)

         project(games_framework VERSION 0.0.1 LANGUAGES CXX)

# The engine runs on Windows only for now: its window, input and OpenGL context use Win32 and WGL, and its audio
# WASAPI. Stopped here, so another system gets this message rather than missing headers or libraries later.
if(NOT WIN32)
    message(FATAL_ERROR "${PROJECT_NAME} builds on Windows only, as its platform layer uses Win32, WGL and WASAPI")
endif()

add_subdirectory(code)
add_subdirectory(modules)
