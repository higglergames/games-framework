#pragma once

#include "binary_file.hpp"

// A WAV file's sound: 8, 16, 24 or 32-bit integer or 32-bit float PCM, in any number of channels, read whole as
// floats from -1 to 1. Short sound effects are kept as WAV, since they need no decoding.
class WavFile
{
public:
    // Throws if it isn't a WAV file, or holds a kind of audio that isn't supported, such as compressed audio.
    explicit WavFile(const BinaryFile& file);

    [[nodiscard]] int channels() const;

    // Frames per second.
    [[nodiscard]] int sample_rate() const;

    // One frame of all the channels after another.
    [[nodiscard]] std::span<const float> samples() const;

    // Gives the samples away, leaving none.
    [[nodiscard]] std::vector<float> take_samples();

private:
    int m_channels    { };
    int m_sample_rate { };

    std::vector<float> m_samples;
};
