target_sources(${PROJECT_NAME} PRIVATE audio.cpp big_endian_reader.cpp binary_file.cpp button.cpp camera.cpp camera_timeline.cpp checkbox.cpp clickable.cpp control.cpp easing.cpp fingerprint.cpp font_atlas.cpp framebuffer.cpp geometry.cpp gizmo.cpp glyph_rasterizer.cpp image.cpp label.cpp layout_group.cpp line_parser.cpp mesh.cpp model.cpp mtl_file.cpp obj_file.cpp ogg_reader.cpp opengl_debug_output.cpp opengl_functions.cpp
        orbit_camera_controller.cpp particle_system.cpp pipeline_state.cpp png_file.cpp rectangle_packer.cpp renderbuffer.cpp renderer.cpp scene.cpp scene_object.cpp screen_quads.cpp settings_file.cpp shader_bindings.cpp shader_program.cpp shader_stage.cpp shadow_map.cpp slider.cpp sound.cpp splash_screen.cpp sprite_atlas.cpp sprite_particle_system.cpp sprite_renderer.cpp stereo_downmix.cpp text_field.cpp text_file.cpp text_layout.cpp text_renderer.cpp texture.cpp texture_sampler.cpp ttf_file.cpp utf8.cpp vorbis_decoder.cpp wav_file.cpp zlib.cpp
        behaviour/action_node.cpp behaviour/blackboard.cpp behaviour/composite_node.cpp behaviour/condition_node.cpp behaviour/decorator_node.cpp behaviour/node.cpp behaviour/parallel.cpp behaviour/selector.cpp behaviour/sequence.cpp behaviour/tree.cpp mathematics/aabb.cpp mathematics/mat4.cpp mathematics/ray.cpp mathematics/view_axes.cpp
        platforms/audio_device.cpp platforms/file_replacer.cpp platforms/message_waiter.cpp platforms/window.cpp platforms/window_context.cpp platforms/window_events.cpp platforms/window_input.cpp platforms/window_manager.cpp)

# The engine's headers are included from this folder, such as "scene.hpp" or "mathematics/vec3.hpp".
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The standard library and Windows headers, precompiled, which every source file expects included first. No source
# file includes them itself, as in the modules.
target_precompile_headers(${PROJECT_NAME} PRIVATE headers.hpp)

# They change what the Windows headers declare.
target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

# Windows, the audio's thread priority, the graphics module for OpenGL, and the mathematics module for core/rgb.hpp.
target_link_libraries(${PROJECT_NAME} PRIVATE user32 gdi32 ole32 shell32 avrt graphics-module mathematics-module)
