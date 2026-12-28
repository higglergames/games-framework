#include "files/binary_file.hpp"
#include "files/icon_file.hpp"
#include "files/png_file.hpp"

// Makes an icon file from a PNG, for the build: see app_icon.cmake. Its arguments are the PNG's path and the icon's.
int wmain(const int argc, wchar_t* argv[])
{
    if (argc != 3)
    {
        std::println(stderr, "The icon maker takes a PNG's path and an icon's");
        return 1;
    }

    try
    {
        IconFile::write(PngFile { BinaryFile { argv[1] } }.image(), argv[2]);
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "Couldn't make the app's icon: {}", exception.what());
        return 1;
    }

    return 0;
}
