#include "audio.hpp"

#include "core/constants.hpp"

namespace
{
    // Decoded music frames played are dropped from the front once there are this many.
    constexpr std::size_t DROP_PLAYED_FRAMES = 8192;

    // The loudest any one volume can be, 16 times or 24 dB louder than as recorded, which is far past where the
    // mix is cut at full scale anyway. A sound's volume times its group's and the overall one, and the pan's
    // boost, then stay far from overflowing a float, which would make silence times infinity: not a number.
    constexpr float LOUDEST_VOLUME = 16.0f;
}

Audio::Audio(const settings& settings)
    : m_volumes(checked_volumes(settings.volumes))
    , m_played_volumes(m_volumes)
{
    try
    {
        m_device = std::make_unique<platform::AudioDevice>([this](const std::span<float> output) { render(output); }, settings.device);

        m_sample_rate = m_device->sample_rate();

        std::println("Playing audio at {} Hz", m_sample_rate);
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "{}, so there will be no sound", exception.what());
    }
}

Audio::~Audio()
{
    m_device.reset();
}

bool Audio::available() const
{
    return m_device != nullptr && m_device->running();
}

sound_handle Audio::play(const Sound& sound, const play_settings& settings)
{
    const std::shared_ptr<const Sound::samples>& samples = sound.data();

    // Once the output is lost, such as headphones unplugged, nothing would play it.
    if (!available() || samples->values.empty())
    {
        return { };
    }

    const auto [left, right] = pan_volumes(checked_volume(settings.volume), settings.pan);

    voice voice
    {
        .samples = samples,
        .step    = static_cast<double>(samples->sample_rate) / static_cast<double>(m_sample_rate) * (std::isfinite(settings.pitch) ? std::max(settings.pitch, 0.01f) : 1.0f),
        .left    = left,
        .right   = right,
        .loop    = settings.loop
    };

    const std::scoped_lock lock { m_mutex };

    voice.id = m_next_id++;

    const sound_handle handle { voice.id };

    send(std::move(voice));

    return handle;
}

void Audio::stop(const sound_handle sound)
{
    const std::scoped_lock lock { m_mutex };

    send(stop_voice { sound.id });
}

void Audio::stop_sounds()
{
    const std::scoped_lock lock { m_mutex };

    send(stop_all_voices { });
}

void Audio::play_music(const Music& music, const music_settings& settings)
{
    // As in play(), and so music_playing() doesn't say it plays.
    if (!available())
    {
        return;
    }

    // Made outside the lock, since reading the headers takes a moment.
    std::unique_ptr<VorbisDecoder> decoder = music.decoder();

    const int    channels = decoder->channels();
    const double step     = static_cast<double>(decoder->sample_rate()) / static_cast<double>(m_sample_rate);

    music_voice voice
    {
        .decoder = std::move(decoder),
        .downmix = StereoDownmix::vorbis(channels),
        .step    = step,
        .volume  = checked_volume(settings.volume),
        .loop    = settings.loop
    };

    const std::scoped_lock lock { m_mutex };

    send(change_music { std::move(voice) });

    ++m_music_changes;
    m_music_playing = true;
}

void Audio::stop_music()
{
    const std::scoped_lock lock { m_mutex };

    send(change_music { std::nullopt });

    ++m_music_changes;
    m_music_playing = false;
}

bool Audio::music_playing() const
{
    const std::scoped_lock lock { m_mutex };

    // Music that was playing when the output was lost is never played to its end, which would clear the flag.
    return m_music_playing && available();
}

void Audio::send(command&& command)
{
    // Without a device, or once its thread has stopped, nothing would ever take them.
    if (m_device == nullptr || !m_device->running())
    {
        return;
    }

    m_commands.push_back(std::move(command));
}

void Audio::set_volume(const float volume)
{
    const std::scoped_lock lock { m_mutex };

    m_volumes.overall = checked_volume(volume);
}

void Audio::set_sound_volume(const float volume)
{
    const std::scoped_lock lock { m_mutex };

    m_volumes.sounds = checked_volume(volume);
}

void Audio::set_music_volume(const float volume)
{
    const std::scoped_lock lock { m_mutex };

    m_volumes.music = checked_volume(volume);
}

float Audio::volume() const
{
    const std::scoped_lock lock { m_mutex };

    return m_volumes.overall;
}

float Audio::sound_volume() const
{
    const std::scoped_lock lock { m_mutex };

    return m_volumes.sounds;
}

float Audio::music_volume() const
{
    const std::scoped_lock lock { m_mutex };

    return m_volumes.music;
}

void Audio::set_muted(const bool muted)
{
    const std::scoped_lock lock { m_mutex };

    m_muted = muted;
}

bool Audio::muted() const
{
    const std::scoped_lock lock { m_mutex };

    return m_muted;
}

void Audio::render(const std::span<float> output)
{
    volume_levels volumes;
    std::uint64_t music_changes = 0;

    {
        const std::scoped_lock lock { m_mutex };

        std::swap(m_commands, m_taken_commands);

        volumes       = m_volumes;
        music_changes = m_music_changes;

        if (m_muted)
        {
            volumes.overall = 0.0f;
        }
    }

    // Outside the lock, since this can free a whole track, when the music changes.
    carry_out(m_taken_commands);

    const bool music_was_playing = m_music.has_value();

    // Only grows, to the largest buffer the output has asked for.
    if (m_sound_mix.size() < output.size())
    {
        m_sound_mix.resize(output.size());
        m_music_mix.resize(output.size());
    }

    const std::span<float> sound_mix = std::span { m_sound_mix }.first(output.size());
    const std::span<float> music_mix = std::span { m_music_mix }.first(output.size());

    std::ranges::fill(sound_mix, 0.0f);
    std::ranges::fill(music_mix, 0.0f);

    for (voice& voice : m_voices)
    {
        mix_voice(voice, sound_mix);
    }

    // Sounds that have played to the end.
    std::erase_if(m_voices, [](const voice& voice) { return voice.samples == nullptr; });

    // Decoding the music allocates, so it can throw. Only the music stops then; the sounds keep playing.
    try
    {
        if (m_music && !mix_music(*m_music, music_mix))
        {
            m_music.reset();
        }
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "The music stopped, since decoding it failed: {}", exception.what());

        m_music.reset();
        std::ranges::fill(music_mix, 0.0f);
    }

    // From the volumes played last to the ones asked for, across the buffer, so a change doesn't jump.
    const float sounds_from = m_played_volumes.sounds * m_played_volumes.overall;
    const float sounds_to   = volumes.sounds * volumes.overall;
    const float music_from  = m_played_volumes.music * m_played_volumes.overall;
    const float music_to    = volumes.music * volumes.overall;

    constexpr auto CHANNELS = static_cast<std::size_t>(platform::AudioDevice::CHANNELS);

    const std::size_t frames = output.size() / CHANNELS;

    for (std::size_t frame = 0; frame < frames; ++frame)
    {
        const float amount       = static_cast<float>(frame + 1) / static_cast<float>(frames);
        const float sound_volume = std::lerp(sounds_from, sounds_to, amount);
        const float music_volume = std::lerp(music_from, music_to, amount);

        for (std::size_t channel = 0; channel < CHANNELS; ++channel)
        {
            const std::size_t index = frame * CHANNELS + channel;

            const float mixed = sound_mix[index] * sound_volume + music_mix[index] * music_volume;

            // Loud mixes are cut at full scale rather than wrapping around. Clamping keeps a value that isn't a
            // number as it is, so one is silenced, should it ever come from a sound, rather than sent to the device.
            output[index] = std::isnan(mixed) ? 0.0f : std::clamp(mixed, -1.0f, 1.0f);
        }
    }

    m_played_volumes = volumes;

    // Unless the music has been changed since the commands were taken, it is now over.
    if (music_was_playing && !m_music)
    {
        const std::scoped_lock lock { m_mutex };

        if (m_music_changes == music_changes)
        {
            m_music_playing = false;
        }
    }
}

void Audio::carry_out(std::vector<command>& commands)
{
    for (command& command : commands)
    {
        if (voice* const started = std::get_if<voice>(&command))
        {
            m_voices.push_back(std::move(*started));
        }
        else if (const stop_voice* const stopped = std::get_if<stop_voice>(&command))
        {
            std::erase_if(m_voices, [stopped](const voice& voice) { return voice.id == stopped->id; });
        }
        else if (std::holds_alternative<stop_all_voices>(command))
        {
            m_voices.clear();
        }
        else if (change_music* const changed = std::get_if<change_music>(&command))
        {
            m_music = std::move(changed->music);
        }
    }

    // Keeps its room, so the next swap hands the other threads a vector that has already grown.
    commands.clear();
}

void Audio::mix_voice(voice& voice, const std::span<float> output) const
{
    const std::vector<float>& values   = voice.samples->values;
    const auto                channels = static_cast<std::size_t>(voice.samples->channels);
    const std::size_t         frames   = values.size() / channels;

    for (std::size_t frame = 0; frame < output.size() / 2; ++frame)
    {
        if (voice.position >= static_cast<double>(frames))
        {
            if (!voice.loop)
            {
                voice.samples = nullptr;
                return;
            }

            voice.position = std::fmod(voice.position, static_cast<double>(frames));
        }

        // Between two frames of the sound, which resamples it to the output's rate.
        const auto        index  = static_cast<std::size_t>(voice.position);
        const auto        amount = static_cast<float>(voice.position - static_cast<double>(index));
        const std::size_t next   = index + 1 < frames ? index + 1 : (voice.loop ? 0 : index);

        const auto sample = [&](const std::size_t at, const std::size_t channel)
        {
            return values[at * channels + std::min(channel, channels - 1)];
        };

        const float left  = std::lerp(sample(index, 0), sample(next, 0), amount);
        const float right = std::lerp(sample(index, 1), sample(next, 1), amount);

        output[frame * 2]     += left * voice.left;
        output[frame * 2 + 1] += right * voice.right;

        voice.position += voice.step;
    }
}

bool Audio::mix_music(music_voice& music, const std::span<float> output) const
{
    const auto        channels = static_cast<std::size_t>(music.downmix.output_channels());
    const std::size_t right    = std::min<std::size_t>(1, channels - 1);

    for (std::size_t frame = 0; frame < output.size() / 2; ++frame)
    {
        // Decodes until the frame after this one is there too.
        bool restarted = false;

        while (static_cast<std::size_t>(music.position) + 1 >= music.frames.size() / channels)
        {
            music.decoded.clear();

            if (music.decoder->decode(music.decoded))
            {
                music.downmix.append(music.decoded, music.frames);

                continue;
            }

            // A track that ends again straight after starting over has nothing in it to play.
            if (!music.loop || restarted)
            {
                return false;
            }

            music.decoder->restart();
            restarted = true;
        }

        const auto  index  = static_cast<std::size_t>(music.position);
        const auto  amount = static_cast<float>(music.position - static_cast<double>(index));
        const auto& values = music.frames;

        output[frame * 2]     += std::lerp(values[index * channels], values[(index + 1) * channels], amount) * music.volume;
        output[frame * 2 + 1] += std::lerp(values[index * channels + right], values[(index + 1) * channels + right], amount) * music.volume;

        music.position += music.step;
    }

    // Played frames are dropped now and then, rather than every time, which would move the rest each time. A
    // track at more than twice the output's rate can step past the frames decoded so far after the last one
    // played, so no more than those are dropped. The next call decodes on from there.
    if (const auto played = std::min(static_cast<std::size_t>(music.position), music.frames.size() / channels); played >= DROP_PLAYED_FRAMES)
    {
        music.frames.erase(music.frames.begin(), music.frames.begin() + static_cast<std::ptrdiff_t>(played * channels));
        music.position -= static_cast<double>(played);
    }

    return true;
}

std::pair<float, float> Audio::pan_volumes(const float volume, const float pan)
{
    // An equal-power pan: a quarter circle from the left to the right. A pan that isn't a number is the middle.
    const float angle = ((std::isnan(pan) ? 0.0f : std::clamp(pan, -1.0f, 1.0f)) + 1.0f) * core::pi / 4.0f;

    return { volume * std::cos(angle) * std::numbers::sqrt2_v<float>, volume * std::sin(angle) * std::numbers::sqrt2_v<float> };
}

float Audio::checked_volume(const float volume)
{
    return std::isfinite(volume) ? std::clamp(volume, 0.0f, LOUDEST_VOLUME) : 0.0f;
}

Audio::volume_levels Audio::checked_volumes(const volume_levels& volumes)
{
    return { .overall = checked_volume(volumes.overall), .sounds = checked_volume(volumes.sounds), .music = checked_volume(volumes.music) };
}
