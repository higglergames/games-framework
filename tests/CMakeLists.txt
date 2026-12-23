# The framework's tests, run by ctest.
include(${PROJECT_SOURCE_DIR}/code/game_engine/testing/test_executable.cmake)

set(engine_directory ${PROJECT_SOURCE_DIR}/code/game_engine)

add_test_executable(${PROJECT_NAME}_tests main.cpp camera_move_tests.cpp game_clock_tests.cpp icon_file_tests.cpp interface_file_tests.cpp interface_transform_tests.cpp language_texts_tests.cpp model_look_tests.cpp settings_file_tests.cpp shake_tests.cpp user_language_tests.cpp values_file_tests.cpp
    ${engine_directory}/camera_move.cpp ${engine_directory}/easing.cpp ${engine_directory}/game_clock.cpp ${engine_directory}/image.cpp ${engine_directory}/interface_transform.cpp ${engine_directory}/model_look.cpp ${engine_directory}/shake.cpp ${engine_directory}/utf8.cpp
    ${engine_directory}/files/file_watcher.cpp ${engine_directory}/files/icon_file.cpp ${engine_directory}/files/interface_file.cpp ${engine_directory}/files/language_texts.cpp ${engine_directory}/files/line_parser.cpp ${engine_directory}/files/settings_file.cpp ${engine_directory}/files/text_file.cpp ${engine_directory}/files/values_file.cpp
    ${engine_directory}/platforms/file_replacer.cpp ${engine_directory}/platforms/file_system.cpp ${engine_directory}/platforms/user_language.cpp ${engine_directory}/platforms/windows_error.cpp)
