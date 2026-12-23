#pragma once

// A pixel as images and textures store it: 8 bits each of red, green, blue and alpha, in that order.
struct rgba8
{
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a;
};