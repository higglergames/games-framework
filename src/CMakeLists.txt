add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE main.cpp window.cpp window_context.cpp window_events.cpp window_input.cpp window_manager.cpp)

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
     target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 opengl32)
