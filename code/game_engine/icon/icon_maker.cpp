#include "files/binary_file.hpp"
#include "files/icon_file.hpp"
#include "files/png_file.hpp"

// Makes an icon file from 2 PNGs, for the build: see app_icon.cmake. Its arguments are the paths of the PNG for the large
// sizes, the one for the small sizes and the icon.
int wmain(const int argc, wchar_t* argv[])
{
    if (argc != 4)
    {
        std::println(stderr, "The icon maker takes the paths of 2 PNGs, for the large and the small sizes, and an icon's");
        return 1;
    }

    try
    {
        IconFile::write(PngFile { BinaryFile { argv[1] } }.image(), PngFile { BinaryFile { argv[2] } }.image(), argv[3]);
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "Couldn't make the app's icon: {}", exception.what());
        return 1;
    }

    return 0;
}
