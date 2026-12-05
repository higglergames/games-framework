add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE buffer.cpp camera.cpp commands.cpp geometry.cpp main.cpp mat4.cpp mesh.cpp opengl_functions.cpp pipeline.cpp renderer.cpp shader.cpp
        shader_program.cpp text_file.cpp vec3.cpp vertex_array.cpp window.cpp window_context.cpp window_events.cpp window_input.cpp
        window_manager.cpp)

target_precompile_headers(${PROJECT_NAME} PRIVATE precompiled.hpp)

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
     target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 opengl32)

# Copy the shaders next to the executable on every build, so edited shaders are picked up.
add_custom_target(${PROJECT_NAME}-shaders ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMENT "Copying shaders")

add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}-shaders)
