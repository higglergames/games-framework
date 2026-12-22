#pragma once

#include "files/vorbis_decoder.hpp"

// A sound held whole in memory, for effects such as clicks and footsteps, played by Audio as often as needed, even
// over itself. Made from a WAV file, or an OGG Vorbis one, which is decoded whole when it is loaded.
class Sound
{
public:
    // The samples, shared with the voices playing them, so a sound playing goes on even if its Sound is gone.
    struct samples
    {
        // 1 or 2: more channels are mixed down to 2, by where their speakers are (see StereoDownmix).
        int channels    { };
        int sample_rate { };

        // One frame of all the channels after another, from -1 to 1.
        std::vector<float> values;
    };

    // Reads a WAV or Ogg Vorbis file, told apart by their contents rather than the name. Throws if it can't be
    // read, or if it is an Ogg file longer than about 3 minutes of stereo at 48,000 Hz, which is one for Music.
    explicit Sound(const std::filesystem::path& path);

    [[nodiscard]] std::chrono::duration<float> duration() const;

    [[nodiscard]] const std::shared_ptr<const samples>& data() const;

private:
    std::shared_ptr<const samples> m_samples;
};

// Music, such as a level's background track, read from an OGG Vorbis file and decoded as it plays, so a long
// track takes the size of its file in memory rather than of its sound.
class Music
{
public:
    // Reads the file and checks it can be decoded. Throws if it can't.
    explicit Music(const std::filesystem::path& path);

    // A new decoder at the start of the track, for playing it.
    [[nodiscard]] std::unique_ptr<VorbisDecoder> decoder() const;

    [[nodiscard]] const std::filesystem::path& path() const;

private:
    std::filesystem::path                         m_path;
    std::shared_ptr<const std::vector<std::byte>> m_file;
};
