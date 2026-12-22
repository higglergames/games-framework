target_sources(${PROJECT_NAME} PRIVATE audio.cpp camera.cpp camera_timeline.cpp easing.cpp fingerprint.cpp font_atlas.cpp geometry.cpp gizmo.cpp glyph_rasterizer.cpp image.cpp mesh.cpp model.cpp
        orbit_camera_controller.cpp particle_system.cpp rectangle_packer.cpp renderer.cpp scene.cpp scene_object.cpp screen_quads.cpp shadow_map.cpp sound.cpp splash_screen.cpp sprite_atlas.cpp sprite_particle_system.cpp sprite_renderer.cpp stereo_downmix.cpp text_layout.cpp text_renderer.cpp utf8.cpp
        behaviour/action_node.cpp behaviour/blackboard.cpp behaviour/composite_node.cpp behaviour/condition_node.cpp behaviour/decorator_node.cpp behaviour/node.cpp behaviour/parallel.cpp behaviour/selector.cpp behaviour/sequence.cpp behaviour/tree.cpp controls/button.cpp controls/checkbox.cpp controls/clickable.cpp controls/control.cpp controls/label.cpp controls/layout_group.cpp controls/slider.cpp controls/text_field.cpp files/big_endian_reader.cpp files/binary_file.cpp files/line_parser.cpp files/mtl_file.cpp files/obj_file.cpp files/ogg_reader.cpp files/png_file.cpp files/settings_file.cpp files/text_file.cpp files/ttf_file.cpp files/vorbis_decoder.cpp files/wav_file.cpp files/zlib.cpp mathematics/aabb.cpp mathematics/mat4.cpp mathematics/ray.cpp mathematics/view_axes.cpp opengl/framebuffer.cpp opengl/opengl_debug_output.cpp opengl/opengl_functions.cpp opengl/pipeline_state.cpp opengl/renderbuffer.cpp opengl/shader_bindings.cpp opengl/shader_program.cpp opengl/shader_stage.cpp opengl/texture.cpp opengl/texture_sampler.cpp
        platforms/audio_device.cpp platforms/file_replacer.cpp platforms/file_system.cpp platforms/message_waiter.cpp platforms/window.cpp platforms/window_context.cpp platforms/window_events.cpp platforms/window_input.cpp platforms/window_manager.cpp platforms/windows_error.cpp)

# The engine's headers are included from this folder, such as "scene.hpp" or "mathematics/vec3.hpp".
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The standard library and Windows headers, precompiled, which every source file expects included first. No source
# file includes them itself, as in the modules.
target_precompile_headers(${PROJECT_NAME} PRIVATE headers.hpp)

# They change what the Windows headers declare.
target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 ole32 shell32 avrt graphics_module mathematics_module)
