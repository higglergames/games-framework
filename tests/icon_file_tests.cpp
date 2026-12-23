#include "icon_file_tests.hpp"

#include "files/icon_file.hpp"

namespace
{
    // A picture all of one color, in red, green, blue and alpha.
    [[nodiscard]] Image picture(const int width, const int height, const std::array<std::uint8_t, 4>& color)
    {
        std::vector<std::byte> pixels;

        for (int pixel = 0; pixel < width * height; ++pixel)
        {
            pixels.append_range(std::as_bytes(std::span { color }));
        }

        return Image { width, height, std::move(pixels) };
    }

    // The pixels of the picture at the size, in blue, green, red and alpha from the top left one, as Windows reads them
    // from an icon file made of it.
    [[nodiscard]] std::vector<std::array<std::uint8_t, 4>> as_windows_reads(const Image& image, const int size)
    {
        const std::filesystem::path path = std::filesystem::temp_directory_path() / "games_framework_icon_test.ico";

        IconFile::write(image, path);

        const HICON icon = static_cast<HICON>(LoadImageW(nullptr, path.c_str(), IMAGE_ICON, size, size, LR_LOADFROMFILE));

        std::filesystem::remove(path);

        check(icon != nullptr, std::format("Windows reads the icon at {} pixels", size));

        ICONINFO info { };
        GetIconInfo(icon, &info);

        std::vector<std::array<std::uint8_t, 4>> pixels(static_cast<std::size_t>(size) * static_cast<std::size_t>(size));

        BITMAPINFO format { .bmiHeader { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = size, .biHeight = -size, .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB } };

        const HDC screen = GetDC(nullptr);
        const int rows   = GetDIBits(screen, info.hbmColor, 0, static_cast<UINT>(size), pixels.data(), &format, DIB_RGB_COLORS);

        ReleaseDC(nullptr, screen);
        DeleteObject(info.hbmColor);
        DeleteObject(info.hbmMask);
        DestroyIcon(icon);

        check_equal(rows, size, "rows of the icon");

        return pixels;
    }
}

void add_icon_file_tests(TestSuite& suite)
{
    suite.add("Windows reads an icon at each of its sizes, in its colors", []
    {
        const Image image = picture(300, 300, { 200, 100, 50, 255 });

        for (const int size : IconFile::SIZES)
        {
            for (const std::array<std::uint8_t, 4>& pixel : as_windows_reads(image, size))
            {
                check(pixel == std::array<std::uint8_t, 4> { 50, 100, 200, 255 }, std::format("a pixel at {}", size));
            }
        }
    });

    suite.add("a picture that isn't square is centred", []
    {
        const auto pixels = as_windows_reads(picture(512, 256, { 255, 0, 0, 255 }), 16);

        check_equal(int { pixels[3 * 16][3] }, 0, "nothing above it");
        check_equal(int { pixels[4 * 16][3] }, 255, "its first row");
        check_equal(int { pixels[11 * 16][3] }, 255, "its last row");
        check_equal(int { pixels[12 * 16][3] }, 0, "nothing below it");
    });

    suite.add("a picture too small for an icon is refused", []
    {
        check_throws([] { IconFile::write(picture(255, 100, { 0, 0, 0, 255 }), "never_written.ico"); }, "255 pixels");
    });
}
