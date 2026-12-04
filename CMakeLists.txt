cmake_minimum_required(VERSION 3.28)

project(games-framework VERSION 0.0.1 LANGUAGES CXX)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/window.cpp
    src/window_context.cpp
    src/window_events.cpp
    src/window_manager.cpp
)

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 opengl32)
