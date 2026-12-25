#include "stereo_downmix.hpp"

#include "math/constants.hpp"

namespace
{
    // A speaker in the middle, heard from both sides at this, sounds as loud as from one. The surrounds come in
    // at the same, a little behind the fronts.
    constexpr float SIDE_GAIN = math::sqrt2 / 2.0f;
}

StereoDownmix StereoDownmix::vorbis(const int channels)
{
    using enum Speaker;

    // From the Vorbis I specification, section 4.3.9.
    static constexpr std::array<std::array<Speaker, 8>, 9> ORDERS
    {{
        { },
        { Centre },
        { FrontLeft, FrontRight },
        { FrontLeft, Centre, FrontRight },
        { FrontLeft, FrontRight, Left, Right },
        { FrontLeft, Centre, FrontRight, Left, Right },
        { FrontLeft, Centre, FrontRight, Left, Right, Effects },
        { FrontLeft, Centre, FrontRight, Left, Right, BackCentre, Effects },
        { FrontLeft, Centre, FrontRight, Left, Right, Left, Right, Effects }
    }};

    if (channels > 2 && static_cast<std::size_t>(channels) < ORDERS.size())
    {
        return { channels, std::span { ORDERS[static_cast<std::size_t>(channels)] }.first(static_cast<std::size_t>(channels)) };
    }

    // Mono, stereo, or no order known: the first two as left and right.
    static constexpr std::array FIRST_TWO { FrontLeft, FrontRight };

    return { channels, std::span { FIRST_TWO }.first(static_cast<std::size_t>(std::clamp(channels, 0, 2))) };
}

StereoDownmix StereoDownmix::wav(const int channels, std::uint32_t speaker_mask)
{
    using enum Speaker;

    // The speaker of each bit of the mask, from the lowest. The front left and right of centre count as front
    // left and right, and the top speakers aren't mixed.
    static constexpr std::array<Speaker, 18> MASK_SPEAKERS
    {
        FrontLeft, FrontRight, Centre, Effects, Left, Right, FrontLeft, FrontRight, BackCentre, Left, Right,
        Unused, Unused, Unused, Unused, Unused, Unused, Unused
    };

    // Without a mask, the speakers usual for the count, as Windows takes them.
    constexpr std::array<std::uint32_t, 9> USUAL_MASKS { 0x0, 0x4, 0x3, 0x7, 0x33, 0x37, 0x3F, 0x70F, 0x63F };

    if (speaker_mask == 0 && channels >= 0 && static_cast<std::size_t>(channels) < USUAL_MASKS.size())
    {
        speaker_mask = USUAL_MASKS[static_cast<std::size_t>(channels)];
    }

    // Mono and stereo play as they are, whatever the mask.
    if (channels <= 2)
    {
        return vorbis(channels);
    }

    std::vector<Speaker> speakers;

    for (std::size_t bit = 0; bit < MASK_SPEAKERS.size() && speakers.size() < static_cast<std::size_t>(channels); ++bit)
    {
        if ((speaker_mask & (1u << bit)) != 0)
        {
            speakers.push_back(MASK_SPEAKERS[bit]);
        }
    }

    // A mask naming fewer speakers than the channels leaves the rest out, as it says nothing of them.
    speakers.resize(static_cast<std::size_t>(channels), Unused);

    return { channels, speakers };
}

StereoDownmix::StereoDownmix(const int channels, const std::span<const Speaker> speakers)
    : m_channels(channels)
{
    for (const Speaker speaker : speakers)
    {
        switch (speaker)
        {
            case Speaker::FrontLeft:  m_gains.push_back({ .left = 1.0f,      .right = 0.0f });      break;
            case Speaker::FrontRight: m_gains.push_back({ .left = 0.0f,      .right = 1.0f });      break;
            case Speaker::Centre:     m_gains.push_back({ .left = SIDE_GAIN, .right = SIDE_GAIN }); break;
            case Speaker::Left:       m_gains.push_back({ .left = SIDE_GAIN, .right = 0.0f });      break;
            case Speaker::Right:      m_gains.push_back({ .left = 0.0f,      .right = SIDE_GAIN }); break;
            case Speaker::BackCentre: m_gains.push_back({ .left = 0.5f,      .right = 0.5f });      break;
            case Speaker::Effects:
            case Speaker::Unused:     m_gains.push_back({ });                                       break;
        }
    }

    // Channels past the speakers given aren't mixed.
    m_gains.resize(static_cast<std::size_t>(std::max(channels, 0)));
}

int StereoDownmix::channels() const
{
    return m_channels;
}

int StereoDownmix::output_channels() const
{
    return std::min(m_channels, 2);
}

void StereoDownmix::append(const std::span<const float> frames, std::vector<float>& output) const
{
    if (m_channels <= 2)
    {
        output.insert(output.end(), frames.begin(), frames.end());

        return;
    }

    const auto        from  = static_cast<std::size_t>(m_channels);
    const std::size_t count = frames.size() / from;

    output.reserve(output.size() + count * 2);

    for (std::size_t frame = 0; frame < count; ++frame)
    {
        float left  = 0.0f;
        float right = 0.0f;

        for (std::size_t channel = 0; channel < from; ++channel)
        {
            const float value = frames[frame * from + channel];

            left  += value * m_gains[channel].left;
            right += value * m_gains[channel].right;
        }

        output.push_back(left);
        output.push_back(right);
    }
}

std::vector<float> StereoDownmix::applied(std::vector<float> frames) const
{
    if (m_channels <= 2)
    {
        return frames;
    }

    std::vector<float> stereo;

    append(frames, stereo);

    return stereo;
}
