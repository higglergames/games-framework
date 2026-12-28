#include "sound.hpp"

#include "stereo_downmix.hpp"
#include "files/binary_file.hpp"
#include "files/wav_file.hpp"

#include "core/utf8.hpp"

namespace
{
    // The file's bytes, which a VorbisDecoder shares.
    std::shared_ptr<const std::vector<std::byte>> shared_content(const BinaryFile& file)
    {
        return std::make_shared<const std::vector<std::byte>>(file.content().begin(), file.content().end());
    }

    // The first bytes of every Ogg file, and of every WAV file.
    constexpr std::string_view OGG_MAGIC = "OggS";
    constexpr std::string_view WAV_MAGIC = "RIFF";

    // The most samples an Ogg file may decode to, 64 MB of them: about 3 minutes of stereo at 48,000 Hz, far more
    // than an effect needs. Silence takes next to nothing in a file, so a small one could otherwise fill the memory.
    constexpr std::size_t MAXIMUM_DECODED_SAMPLES = std::size_t { 1 } << 24;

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

    // Made from the file's channel order, once the channels are known.
    std::optional<StereoDownmix> downmix;

    // By what the file holds rather than its name, so Click.OGG, or an Ogg file named .wav, plays too.
    if (starts_with(file, OGG_MAGIC))
    {
        VorbisDecoder decoder { shared_content(file) };

        sound.channels    = decoder.channels();
        sound.sample_rate = decoder.sample_rate();

        downmix = StereoDownmix::vorbis(sound.channels);

        while (decoder.decode(sound.values))
        {
            if (sound.values.size() > MAXIMUM_DECODED_SAMPLES)
            {
                throw std::runtime_error(std::format("{}: is too long for a sound, which is held whole in memory: play it as music instead", core::utf8::to_string(path)));
            }
        }
    }
    else if (starts_with(file, WAV_MAGIC))
    {
        WavFile wav { file };

        sound.channels    = wav.channels();
        sound.sample_rate = wav.sample_rate();
        sound.values      = wav.take_samples();

        downmix = StereoDownmix::wav(sound.channels, wav.speaker_mask());
    }
    else
    {
        throw std::runtime_error(std::format("{}: isn't a WAV or Ogg file", core::utf8::to_string(path)));
    }

    sound.values   = downmix->applied(std::move(sound.values));
    sound.channels = downmix->output_channels();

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
