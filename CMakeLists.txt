 cmake_minimum_required(VERSION 4.4)

project(games_framework VERSION 0.0.2 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "${PROJECT_NAME} builds on Windows only, as its platform layer uses Win32, WGL and WASAPI")
endif()

# The C++ runtime is linked into the executable, so it runs on a PC without the Visual C++ redistributable rather
# than failing before main() with a box about a missing DLL. Debug's runtime, which checks more, is never on
# players' PCs anyway. Set here, before any target is made, as the modules must use the same one or they don't link.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(code)
add_subdirectory(modules)
