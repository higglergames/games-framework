add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE audio.cpp big_endian_reader.cpp binary_file.cpp buffer.cpp button.cpp camera.cpp camera_timeline.cpp checkbox.cpp clickable.cpp commands.cpp control.cpp easing.cpp fingerprint.cpp font_atlas.cpp framebuffer.cpp geometry.cpp gizmo.cpp glyph_rasterizer.cpp image.cpp label.cpp layout_group.cpp line_parser.cpp main.cpp mesh.cpp model.cpp mtl_file.cpp obj_file.cpp ogg_reader.cpp opengl_debug_output.cpp opengl_functions.cpp
        options_menu.cpp orbit_camera_controller.cpp pipeline.cpp png_file.cpp rectangle_packer.cpp renderbuffer.cpp renderer.cpp scene.cpp scene_object.cpp settings_file.cpp shader_bindings.cpp shader_program.cpp shader_stage.cpp shadow_map.cpp slider.cpp sound.cpp splash_screen.cpp sprite_atlas.cpp sprite_renderer.cpp text_field.cpp text_file.cpp text_layout.cpp text_renderer.cpp texture.cpp texture_sampler.cpp ttf_file.cpp utf8.cpp vertex_array.cpp vorbis_decoder.cpp wav_file.cpp zlib.cpp
        behaviour/action_node.cpp behaviour/blackboard.cpp behaviour/composite_node.cpp behaviour/condition_node.cpp behaviour/decorator_node.cpp behaviour/node.cpp behaviour/parallel.cpp behaviour/selector.cpp behaviour/sequence.cpp behaviour/tree.cpp
        mathematics/aabb.cpp mathematics/mat4.cpp mathematics/ray.cpp mathematics/vec2.cpp mathematics/vec3.cpp mathematics/view_axes.cpp
        platforms/audio_device.cpp platforms/window.cpp platforms/window_context.cpp platforms/window_events.cpp platforms/window_input.cpp platforms/window_manager.cpp)

 target_precompile_headers(${PROJECT_NAME} PRIVATE headers.hpp)

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

# Warnings, so slips such as an unused parameter don't compile quietly. Keep the build at 0 of them.
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive-)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# The repository's folder, so tools in the app, such as recording the showcase's camera keys, can write to its
# files rather than to the copies next to the executable.
target_compile_definitions(${PROJECT_NAME} PRIVATE "SOURCE_DIRECTORY=\"${PROJECT_SOURCE_DIR}\"")
     target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 opengl32 ole32 avrt mathematics-module)

# Copy the shaders, models, fonts, sprites, sounds, splash screen and cinematics next to the executable on every build, so edited files are picked up.
add_custom_target(${PROJECT_NAME}-assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/models  $<TARGET_FILE_DIR:${PROJECT_NAME}>/models
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/fonts   $<TARGET_FILE_DIR:${PROJECT_NAME}>/fonts
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/sprites $<TARGET_FILE_DIR:${PROJECT_NAME}>/sprites
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/sounds  $<TARGET_FILE_DIR:${PROJECT_NAME}>/sounds
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/splash  $<TARGET_FILE_DIR:${PROJECT_NAME}>/splash
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/cinematics $<TARGET_FILE_DIR:${PROJECT_NAME}>/cinematics
    COMMENT "Copying shaders, models, fonts, sprites, sounds, the splash screen and cinematics")

add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}-assets)
