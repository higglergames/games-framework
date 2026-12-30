# Gives a program its icon, which Explorer, the taskbar and its windows show, from a PNG of at least 256 x 256 pixels. The
# build makes the icon file from it, at every size Windows needs, and again when the PNG changes.
#
# The sizes up to 32 pixels, as the title bar and the taskbar show, are made from small_picture, a PNG of at least 32 x 32
# pixels. It can be a plainer drawing, as small details blur there, or the same PNG as picture.
#
# Without picture, the program has Windows' default icon. Configure again after adding it or taking it away.
function(add_app_icon name picture small_picture)
    if(NOT EXISTS ${picture})
        message(STATUS "${name} has Windows' default icon, as there is no ${picture}")
        return()
    endif()

    if(NOT EXISTS ${small_picture})
        message(FATAL_ERROR "The icon of ${name} has no picture for its small sizes: there is no ${small_picture}")
    endif()

    set(engine_directory ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..)

    # A small program that makes the icon file, built like the engine from the parts it needs.
    set(maker ${name}_icon_maker)

    add_executable(${maker} ${engine_directory}/icon/icon_maker.cpp ${engine_directory}/image.cpp
        ${engine_directory}/files/big_endian_reader.cpp ${engine_directory}/files/binary_file.cpp ${engine_directory}/files/icon_file.cpp ${engine_directory}/files/png_file.cpp ${engine_directory}/files/zlib.cpp
        ${engine_directory}/platforms/file_replacer.cpp ${engine_directory}/platforms/windows_error.cpp)

    target_include_directories(${maker} PRIVATE ${engine_directory})
    target_precompile_headers(${maker} PRIVATE ${engine_directory}/headers.hpp)
    target_compile_definitions(${maker} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(${maker} PRIVATE graphics_module mathematics_module utilities_module)

    if(MSVC)
        target_compile_options(${maker} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${maker} PRIVATE -Wall -Wextra -Wpedantic -municode)
        target_link_options(${maker} PRIVATE -municode)
    endif()

    set(icon ${CMAKE_CURRENT_BINARY_DIR}/app_icon.ico)

    add_custom_command(OUTPUT ${icon}
        COMMAND ${maker} ${picture} ${small_picture} ${icon}
        DEPENDS ${maker} ${picture} ${small_picture}
        COMMENT "Making the app's icon"
        VERBATIM)

    # The number is platform::Window's APP_ICON, by which windows find it.
    set(resource ${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc)

    file(CONFIGURE OUTPUT ${resource} CONTENT "1 ICON \"@icon@\"\n" @ONLY)
    set_source_files_properties(${resource} PROPERTIES OBJECT_DEPENDS ${icon})

    target_sources(${name} PRIVATE ${resource} ${icon})
endfunction()
