#include "sound.hpp"

#include "binary_file.hpp"
#include "wav_file.hpp"

namespace
{
    // Mixes the frames down to 2 channels when there are more, keeping the first two, which are the left and
    // right ones in both WAV and Vorbis.
    std::vector<float> at_most_stereo(std::vector<float> values, const int channels)
    {
        if (channels <= 2)
        {
            return values;
        }

        const auto        from   = static_cast<std::size_t>(channels);
        const std::size_t frames = values.size() / from;

        std::vector<float> stereo(frames * 2);

        for (std::size_t frame = 0; frame < frames; ++frame)
        {
            stereo[frame * 2]     = values[frame * from];
            stereo[frame * 2 + 1] = values[frame * from + 1];
        }

        return stereo;
    }

    // The file's bytes, which a VorbisDecoder shares.
    std::shared_ptr<const std::vector<std::byte>> shared_content(const BinaryFile& file)
    {
        return std::make_shared<const std::vector<std::byte>>(file.content().begin(), file.content().end());
    }

    // The first bytes of every Ogg file, and of every WAV file.
    constexpr std::string_view OGG_MAGIC = "OggS";
    constexpr std::string_view WAV_MAGIC = "RIFF";

    // Whether the file starts with the magic, whatever its name says.
    bool starts_with(const BinaryFile& file, const std::string_view magic)
    {
        const std::span<const std::byte> content = file.content();

        return content.size() >= magic.size() && std::ranges::equal(content.first(magic.size()), magic, [](const std::byte byte, const char character)
        {
            return std::to_integer<char>(byte) == character;
        });
    }
}

Sound::Sound(const std::filesystem::path& path)
{
    samples sound;

    const BinaryFile file { path };

    // By what the file holds rather than its name, so Click.OGG, or an Ogg file named .wav, plays too.
    if (starts_with(file, OGG_MAGIC))
    {
        VorbisDecoder decoder { shared_content(file) };

        sound.channels    = decoder.channels();
        sound.sample_rate = decoder.sample_rate();

        while (decoder.decode(sound.values))
        {
        }
    }
    else if (starts_with(file, WAV_MAGIC))
    {
        WavFile wav { file };

        sound.channels    = wav.channels();
        sound.sample_rate = wav.sample_rate();
        sound.values      = wav.take_samples();
    }
    else
    {
        throw std::runtime_error(std::format("{}: isn't a WAV or Ogg file", path.string()));
    }

    sound.values   = at_most_stereo(std::move(sound.values), sound.channels);
    sound.channels = std::min(sound.channels, 2);

    m_samples = std::make_shared<const samples>(std::move(sound));
}

std::chrono::duration<float> Sound::duration() const
{
    const auto frames = static_cast<float>(m_samples->values.size() / static_cast<std::size_t>(m_samples->channels));

    return std::chrono::duration<float> { frames / static_cast<float>(m_samples->sample_rate) };
}

const std::shared_ptr<const Sound::samples>& Sound::data() const
{
    return m_samples;
}

Music::Music(const std::filesystem::path& path)
    : m_path(path)
    , m_file(shared_content(BinaryFile { path }))
{
    // Reads the headers, which throws if the file isn't Vorbis that can be decoded.
    (void)decoder();
}

std::unique_ptr<VorbisDecoder> Music::decoder() const
{
    return std::make_unique<VorbisDecoder>(m_file);
}

const std::filesystem::path& Music::path() const
{
    return m_path;
}
