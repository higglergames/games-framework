#pragma once

#include "platforms/audio_device.hpp"
#include "sound.hpp"

// A sound playing, for stopping it.
struct sound_handle
{
    std::uint64_t id { };
};

// Plays sounds and music through the default audio output, mixing everything playing into it. Sounds can be played
// from any thread. Without an audio output the game still runs, silently.
//
//     Audio audio { { } };
//
//     const Sound click { "sounds/click.wav" };
//     const Music theme { "sounds/music.ogg" };
//
//     audio.play_music(theme, { .volume = 0.5f });
//     button.on_click([&audio, &click] { audio.play(click); });
class Audio
{
public:
    struct settings
    {
        // Everything is played this loud, from 0 up.
        float volume { 1.0f };

        platform::AudioDevice::settings device;
    };

    struct play_settings
    {
        float volume { 1.0f };

        // From -1, the left only, through 0, both evenly, to 1, the right only.
        float pan { };

        // How much faster to play it, which also raises its pitch: 2 is an octave up.
        float pitch { 1.0f };

        // Plays it again from the start when it ends, until stopped.
        bool loop { };
    };

    struct music_settings
    {
        float volume { 1.0f };

        // Plays it again from the start when it ends, without a gap.
        bool loop { true };
    };

    // Opens the default audio output. If there is none, it reports that and stays silent.
    explicit Audio(const settings& settings);

    // Stops the output before anything it plays from goes away.
    ~Audio();

    Audio(const Audio&)            = delete;
    Audio& operator=(const Audio&) = delete;

    // Whether sound is reaching an output.
    [[nodiscard]] bool available() const;

    // Starts the sound. It can play many times over itself.
    sound_handle play(const Sound& sound, const play_settings& settings = { });

    void stop(sound_handle sound);
    void stop_sounds();

    // Starts the music, in place of any already playing.
    void play_music(const Music& music, const music_settings& settings = { });
    void stop_music();

    [[nodiscard]] bool music_playing() const;

    void set_volume(float volume);
    void set_music_volume(float volume);

private:
    struct voice
    {
        std::uint64_t id { };

        std::shared_ptr<const Sound::samples> samples;

        // Where it is in the sound, in its frames, and how far it moves for each output frame.
        double position { };
        double step     { };

        // Each side's volume, with the pan in it.
        float left  { };
        float right { };

        bool loop { };
    };

    struct music_voice
    {
        std::unique_ptr<VorbisDecoder> decoder;

        // Decoded frames, from the oldest not yet dropped, where between them it is, and how far it moves for
        // each output frame.
        std::vector<float> frames;
        double             position { };
        double             step     { };

        float volume { };
        bool  loop   { };
    };

    // Adds everything playing to the frames, called on the audio thread.
    void render(std::span<float> output);

    void mix_voice(voice& voice, std::span<float> output) const;

    // Returns false when the music has ended.
    bool mix_music(music_voice& music, std::span<float> output) const;

    // Each side's volume for a pan, keeping the sound as loud across the middle.
    [[nodiscard]] static std::pair<float, float> pan_volumes(float volume, float pan);

    mutable std::mutex m_mutex;

    float m_volume { 1.0f };

    std::vector<voice>         m_voices;
    std::optional<music_voice> m_music;
    std::uint64_t              m_next_id { 1 };

    int m_sample_rate { };

    // Last, so its thread stops first.
    std::unique_ptr<platform::AudioDevice> m_device;
};
