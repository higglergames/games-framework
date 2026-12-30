# Makes a program of tests and registers it with CTest, so ctest runs it. After the name come its sources: the tests,
# with a main() that runs a TestSuite, and the .cpp files they test, from the game or the engine, with those they need.
# Only these are built, so tests of a game's rules don't need the rest of the engine.
#
# The root CMakeLists.txt must call enable_testing() before the folder of the tests is added, or ctest finds none.
function(add_test_executable name)
    set(engine_directory ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..)

    add_executable(${name} ${ARGN} ${engine_directory}/testing/test_suite.cpp)

    # The engine's headers are included as in the engine, such as "model.hpp", and the game's from the code folder, such
    # as "game/board.hpp".
    target_include_directories(${name} PRIVATE ${engine_directory} ${engine_directory}/..)

    # Built like the engine: its precompiled header, definitions, warnings and modules.
    target_precompile_headers(${name} PRIVATE ${engine_directory}/headers.hpp)
    target_compile_definitions(${name} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(${name} PRIVATE graphics_module platforms_module mathematics_module utilities_module)

    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME ${name} COMMAND ${name})
endfunction()
