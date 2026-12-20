#pragma once

// Mixes sound with more than two channels, such as 5.1, down to stereo, as the audio device plays it. Each channel
// goes to the side its speaker is on: the centre to both at 0.71, so it sounds as loud as from one speaker, the
// surrounds to their side at 0.71, and the low-frequency effects channel nowhere, since it only adds to what the
// others hold. Which channel is which speaker depends on the file format. Mono and stereo pass through as they are.
class StereoDownmix
{
public:
    // The channel order of Vorbis: 3 channels are left, centre, right, and 5.1 is front left, centre, front right,
    // rear left, rear right, then the effects. Past 8 channels Vorbis says no order, so the first two are taken
    // as left and right, and the rest left out.
    [[nodiscard]] static StereoDownmix vorbis(int channels);

    // The channel order of WAV: the speakers in the mask, from its lowest bit, as WAVE_FORMAT_EXTENSIBLE gives
    // them, or the usual ones for the count without a mask (0), such as front left, front right, centre, effects,
    // back left, back right for 5.1. Channels past the mask's speakers are left out.
    [[nodiscard]] static StereoDownmix wav(int channels, std::uint32_t speaker_mask);

    // How many channels it mixes from, and to: 1 or 2.
    [[nodiscard]] int channels() const;
    [[nodiscard]] int output_channels() const;

    // Adds the frames, one frame of all the channels after another, to the end of output, mixed down.
    void append(std::span<const float> frames, std::vector<float>& output) const;

    // The frames mixed down, or as they are when they need no mixing.
    [[nodiscard]] std::vector<float> applied(std::vector<float> frames) const;

private:
    // Where a speaker is heard, which sets how much of it goes to each side.
    enum class Speaker
    {
        FrontLeft,
        FrontRight,
        Centre,
        Effects,
        Left,
        Right,
        BackCentre,
        Unused
    };

    // How much of a channel goes to each side.
    struct gains
    {
        float left  { };
        float right { };
    };

    StereoDownmix(int channels, std::span<const Speaker> speakers);

    int                m_channels { };
    std::vector<gains> m_gains;
};
