target_sources(${PROJECT_NAME} PRIVATE application.cpp audio.cpp camera.cpp camera_move.cpp camera_timeline.cpp debug_keys.cpp easing.cpp fingerprint.cpp font_atlas.cpp game_clock.cpp geometry.cpp gizmo.cpp glyph_rasterizer.cpp image.cpp interface_layout.cpp interface_screen.cpp interface_transform.cpp mesh.cpp model.cpp model_look.cpp
        orbit_camera_controller.cpp particle_system.cpp rectangle_packer.cpp renderer.cpp scene.cpp scene_object.cpp screen_quads.cpp shadow_map.cpp shake.cpp sound.cpp splash_screen.cpp sprite_atlas.cpp sprite_particle_system.cpp sprite_renderer.cpp stereo_downmix.cpp text_layout.cpp text_renderer.cpp utf8.cpp
        behaviour/action_node.cpp behaviour/blackboard.cpp behaviour/composite_node.cpp behaviour/condition_node.cpp behaviour/decorator_node.cpp behaviour/node.cpp behaviour/parallel.cpp behaviour/selector.cpp behaviour/sequence.cpp behaviour/tree.cpp controls/button.cpp controls/checkbox.cpp controls/clickable.cpp controls/control.cpp controls/label.cpp controls/layout_group.cpp controls/picture.cpp controls/slider.cpp controls/text_field.cpp files/big_endian_reader.cpp files/binary_file.cpp files/file_watcher.cpp files/interface_file.cpp files/language_texts.cpp files/line_parser.cpp files/mtl_file.cpp files/obj_file.cpp files/ogg_reader.cpp files/png_file.cpp files/settings_file.cpp files/text_file.cpp files/ttf_file.cpp files/values_file.cpp files/vorbis_decoder.cpp files/wav_file.cpp files/zlib.cpp mathematics/aabb.cpp mathematics/mat4.cpp mathematics/ray.cpp mathematics/view_axes.cpp opengl/framebuffer.cpp opengl/opengl_debug_output.cpp opengl/opengl_functions.cpp opengl/pipeline_state.cpp opengl/renderbuffer.cpp opengl/shader_bindings.cpp opengl/shader_program.cpp opengl/shader_stage.cpp opengl/texture.cpp opengl/texture_sampler.cpp
        platforms/app_folders.cpp platforms/audio_device.cpp platforms/file_replacer.cpp platforms/file_system.cpp platforms/log_file.cpp platforms/message_waiter.cpp platforms/user_language.cpp platforms/window.cpp platforms/window_context.cpp platforms/window_events.cpp platforms/window_input.cpp platforms/window_manager.cpp platforms/windows_error.cpp)

# The engine's headers are included from this folder, such as "scene.hpp" or "mathematics/vec3.hpp".
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The standard library and Windows headers, precompiled, which every source file expects included first. No source
# file includes them itself, as in the modules.
target_precompile_headers(${PROJECT_NAME} PRIVATE headers.hpp)

# They change what the Windows headers declare.
target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 ole32 shell32 avrt graphics_module mathematics_module)
