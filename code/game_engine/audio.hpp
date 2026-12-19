#pragma once

#include "sound.hpp"

#include "platforms/audio_device.hpp"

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
    // How loud each group plays, from 0 up, such as from a settings menu's sliders. Sounds play at the sound
    // volume and music at the music volume, both times the overall volume. Here and everywhere else, a volume
    // that isn't a finite number is 0, and one above 16 is 16, so it can't spread into the mix.
    struct volume_levels
    {
        float overall { 1.0f };
        float sounds  { 1.0f };
        float music   { 1.0f };
    };

    struct settings
    {
        volume_levels volumes;

        platform::AudioDevice::settings device;
    };

    struct play_settings
    {
        float volume { 1.0f };

        // From -1, the left only, through 0, both evenly, to 1, the right only. NaN is 0.
        float pan { };

        // How much faster to play it, which also raises its pitch: 2 is an octave up. At least 0.01, and 1 if it
        // isn't a finite number.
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
    sound_handle play(const Sound& sound, const play_settings& settings);

    void stop(sound_handle sound);
    void stop_sounds();

    // Starts the music, in place of any already playing.
    void play_music(const Music& music, const music_settings& settings);
    void stop_music();

    [[nodiscard]] bool music_playing() const;

    // Changes take a moment to fade in, so dragging a volume slider doesn't crackle.
    void set_volume(float volume);
    void set_sound_volume(float volume);
    void set_music_volume(float volume);

    [[nodiscard]] float volume() const;
    [[nodiscard]] float sound_volume() const;
    [[nodiscard]] float music_volume() const;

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

    // Fills the frames with everything playing, called on the audio thread.
    void render(std::span<float> output);

    void mix_voice(voice& voice, std::span<float> output) const;

    // Returns false when the music has ended.
    bool mix_music(music_voice& music, std::span<float> output) const;

    // Each side's volume for a pan, keeping the sound as loud across the middle.
    [[nodiscard]] static std::pair<float, float> pan_volumes(float volume, float pan);

    // The volume, from 0 to 16, or 0 if it isn't a finite number.
    [[nodiscard]] static float checked_volume(float volume);

    // Each of the levels as checked_volume gives it.
    [[nodiscard]] static volume_levels checked_volumes(const volume_levels& volumes);

    mutable std::mutex m_mutex;

    volume_levels m_volumes;

    // The volumes the audio thread last played at, which it fades from to m_volumes over each buffer.
    volume_levels m_played_volumes;

    // The sounds and the music mixed apart, at full volume, before their volumes, kept to save making them again.
    std::vector<float> m_sound_mix;
    std::vector<float> m_music_mix;

    std::vector<voice>         m_voices;
    std::optional<music_voice> m_music;
    std::uint64_t              m_next_id { 1 };

    int m_sample_rate { };

    // Last, so its thread stops first.
    std::unique_ptr<platform::AudioDevice> m_device;
};
