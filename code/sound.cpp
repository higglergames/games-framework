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

    std::shared_ptr<const std::vector<std::byte>> read_file(const std::filesystem::path& path)
    {
        const BinaryFile file { path };

        return std::make_shared<const std::vector<std::byte>>(file.content().begin(), file.content().end());
    }
}

Sound::Sound(const std::filesystem::path& path)
{
    samples sound;

    if (path.extension() == ".ogg")
    {
        VorbisDecoder decoder { read_file(path) };

        sound.channels    = decoder.channels();
        sound.sample_rate = decoder.sample_rate();

        while (decoder.decode(sound.values))
        {
        }
    }
    else
    {
        WavFile file { BinaryFile { path } };

        sound.channels    = file.channels();
        sound.sample_rate = file.sample_rate();
        sound.values      = file.take_samples();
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
    , m_file(read_file(path))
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
