add_executable(${PROJECT_NAME})

# The game itself: main() here, and the game's classes, from its loop to the wanderer in the yard, in the game folder.
target_sources(${PROJECT_NAME} PRIVATE main.cpp)

add_subdirectory(game)
add_subdirectory(game_engine)

# The game's own icon, if it has a picture for it.
include(game_engine/icon/app_icon.cmake)
add_app_icon(${PROJECT_NAME} ${PROJECT_SOURCE_DIR}/icon/icon.png)

# Debug is a console program, so its messages, such as the OpenGL version and failures to save the settings, show
# in a console window next to the game. The other builds are Windows programs without one, for players, and show
# only an error that stops the game, in a message box. main() stays the entry point in both.
set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)

if(MSVC)
    target_link_options(${PROJECT_NAME} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/ENTRY:mainCRTStartup>)
endif()

# The C++ runtime is linked into the executable, so it runs on a PC without the Visual C++ redistributable rather
# than failing before main() with a box about a missing DLL. Debug's runtime, which checks more, is never on
# players' PCs anyway.
set_target_properties(${PROJECT_NAME} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Warnings, so slips such as an unused parameter don't compile quietly. Keep the build at 0 of them.
#
# The sources are UTF-8 without a BOM, and so are the strings the game uses. MSVC is told so with /utf-8, for both
# the files it reads and the strings it writes, as it would otherwise take both to be in the build PC's code page:
# then a literal such as " » " comes out right only on code pages that pass its bytes through as they are, and on
# others, such as Japanese, it changes or warns. GCC and Clang read and write UTF-8 already.
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# The repository's folder, so tools in the app, such as recording the showcase's camera keys, can write to its
# files rather than to the copies next to the executable. Only in Debug: the other builds are for players, whose PCs
# don't have it, so there it is empty and those tools are off.
target_compile_definitions(${PROJECT_NAME} PRIVATE "SOURCE_DIRECTORY=\"$<$<CONFIG:Debug>:${PROJECT_SOURCE_DIR}>\"")

# Copy the shaders, models, fonts, sprites, sounds, splash screen and cinematics next to the executable on every build, so edited files are picked up.
add_custom_target(${PROJECT_NAME}_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/shaders    $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/models     $<TARGET_FILE_DIR:${PROJECT_NAME}>/models
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/fonts      $<TARGET_FILE_DIR:${PROJECT_NAME}>/fonts
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/sprites    $<TARGET_FILE_DIR:${PROJECT_NAME}>/sprites
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/sounds     $<TARGET_FILE_DIR:${PROJECT_NAME}>/sounds
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/splash     $<TARGET_FILE_DIR:${PROJECT_NAME}>/splash
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${PROJECT_SOURCE_DIR}/cinematics $<TARGET_FILE_DIR:${PROJECT_NAME}>/cinematics
    COMMENT "Copying shaders, models, fonts, sprites, sounds, the splash screen and cinematics")

add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}_assets)
