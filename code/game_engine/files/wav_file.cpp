#include "wav_file.hpp"

#include "core/utf8.hpp"

namespace
{
    // The highest sample rate accepted, as audio files go up to. A damaged header can claim billions, which
    // would have the mixer step through a sound faster than it can be heard.
    constexpr int MAXIMUM_SAMPLE_RATE = 192000;

    // The format codes this reads: plain PCM, float, and the extensible format whose sub-format gives one of them.
    constexpr std::uint16_t PCM_FORMAT        = 1;
    constexpr std::uint16_t FLOAT_FORMAT      = 3;
    constexpr std::uint16_t EXTENSIBLE_FORMAT = 0xFFFE;

    // The size of the format chunk without the extensible format's part.
    constexpr std::uint32_t FORMAT_CHUNK_SIZE = 16;

    std::uint32_t read_little_endian(const std::span<const std::byte> data, const std::size_t offset, const std::size_t bytes)
    {
        if (offset + bytes > data.size())
        {
            throw std::runtime_error("The WAV file is cut off");
        }

        std::uint32_t value = 0;

        for (std::size_t index = 0; index < bytes; ++index)
        {
            value |= std::to_integer<std::uint32_t>(data[offset + index]) << (8 * index);
        }

        return value;
    }

    bool has_tag(const std::span<const std::byte> data, const std::size_t offset, const std::string_view tag)
    {
        if (offset + tag.size() > data.size())
        {
            return false;
        }

        return std::ranges::equal(data.subspan(offset, tag.size()), tag, [](const std::byte byte, const char letter) { return std::to_integer<char>(byte) == letter; });
    }
}

WavFile::WavFile(const BinaryFile& file)
{
    const std::span<const std::byte> data = file.content();

    const auto fail = [&file](const std::string_view message)
    {
        throw std::runtime_error(std::format("{}: {}", core::utf8::to_string(file.path()), message));
    };

    if (!has_tag(data, 0, "RIFF") || !has_tag(data, 8, "WAVE"))
    {
        fail("isn't a WAV file");
    }

    std::uint16_t format          = 0;
    std::uint16_t bits_per_sample = 0;

    std::span<const std::byte> pcm;

    // Chunks follow the header, each with its tag and size, padded to an even size.
    for (std::size_t offset = 12; offset + 8 <= data.size();)
    {
        const std::size_t body = offset + 8;

        std::size_t size = read_little_endian(data, offset + 4, 4);

        if (body + size > data.size())
        {
            // A WAV written to a pipe can't have its data size filled in afterwards, and is left with a size such as
            // 0xFFFFFFFF; a download cut short has its data end early too. Like most players, this keeps the
            // samples up to the end of the file. Any other chunk cut off is an error.
            if (!has_tag(data, offset, "data"))
            {
                fail("is cut off");
            }

            size = data.size() - body;
        }

        if (has_tag(data, offset, "fmt "))
        {
            // Its first 16 bytes hold everything read below but the extensible format's. A shorter one would have
            // them read from the next chunk.
            if (size < FORMAT_CHUNK_SIZE)
            {
                fail(std::format("has a format chunk of {} bytes, shorter than the {} it needs", size, FORMAT_CHUNK_SIZE));
            }

            format          = static_cast<std::uint16_t>(read_little_endian(data, body, 2));
            m_channels      = static_cast<int>(read_little_endian(data, body + 2, 2));
            m_sample_rate   = static_cast<int>(read_little_endian(data, body + 4, 4));
            bits_per_sample = static_cast<std::uint16_t>(read_little_endian(data, body + 14, 2));

            // The extensible format keeps its speakers after the valid bits, and the real format at the start of
            // its sub-format.
            if (format == EXTENSIBLE_FORMAT && size >= 26)
            {
                m_speaker_mask = read_little_endian(data, body + 20, 4);
                format         = static_cast<std::uint16_t>(read_little_endian(data, body + 24, 2));
            }
        }
        else if (has_tag(data, offset, "data"))
        {
            pcm = data.subspan(body, size);
        }

        offset = body + size + size % 2;
    }

    if (m_channels <= 0 || m_sample_rate <= 0 || pcm.empty())
    {
        fail("has no audio");
    }

    if (m_sample_rate > MAXIMUM_SAMPLE_RATE)
    {
        fail(std::format("has a sample rate of {} Hz, above {} Hz", m_sample_rate, MAXIMUM_SAMPLE_RATE));
    }

    const bool integer = format == PCM_FORMAT && (bits_per_sample == 8 || bits_per_sample == 16 || bits_per_sample == 24 || bits_per_sample == 32);
    const bool real    = format == FLOAT_FORMAT && bits_per_sample == 32;

    if (!integer && !real)
    {
        fail(std::format("holds format {} with {} bits a sample, which isn't supported", format, bits_per_sample));
    }

    const std::size_t sample_bytes = bits_per_sample / 8;
    const std::size_t frame_bytes  = sample_bytes * static_cast<std::size_t>(m_channels);
    const std::size_t count        = pcm.size() / frame_bytes * static_cast<std::size_t>(m_channels);

    m_samples.resize(count);

    for (std::size_t index = 0; index < count; ++index)
    {
        const std::uint32_t raw = read_little_endian(pcm, index * sample_bytes, sample_bytes);

        if (real)
        {
            // Infinities and NaN, which a damaged file can hold, are silence, so they don't spread into the mix.
            const float value = std::bit_cast<float>(raw);

            m_samples[index] = std::isfinite(value) ? value : 0.0f;
        }
        else if (bits_per_sample == 8)
        {
            // 8-bit samples alone are unsigned, around 128.
            m_samples[index] = (static_cast<float>(raw) - 128.0f) / 128.0f;
        }
        else
        {
            // Sign-extended from the top of 32 bits.
            const int  shift        = 32 - bits_per_sample;
            const auto signed_value = static_cast<std::int32_t>(raw << shift) >> shift;

            m_samples[index] = static_cast<float>(signed_value) / static_cast<float>(std::uint32_t { 1 } << (bits_per_sample - 1));
        }
    }
}

int WavFile::channels() const
{
    return m_channels;
}

std::uint32_t WavFile::speaker_mask() const
{
    return m_speaker_mask;
}

int WavFile::sample_rate() const
{
    return m_sample_rate;
}

std::span<const float> WavFile::samples() const
{
    return m_samples;
}

std::vector<float> WavFile::take_samples()
{
    return std::move(m_samples);
}
