#pragma once

#include "sound.hpp"
#include "stereo_downmix.hpp"

#include "platforms/audio_device.hpp"

// A sound playing, for stopping it.
struct sound_handle
{
    std::uint64_t id { };
};

// Plays sounds and music through the default audio output, mixing everything playing into it. Sounds can be played
// from any thread. Without an audio output the game still runs, silently.
//
// Playing and stopping take effect at the start of the output's next buffer, a few milliseconds later: they only
// leave a command for the audio thread, which then mixes without holding the lock the other threads take.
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

        // From -1, the left only, through 0, both evenly, to 1, the right only. NaN is 0. The pan keeps the sound
        // as loud as it moves: each side is at the full volume at its end, and at 0.71 of it, -3 dB, in the middle.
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

    // Whether sound is being made: there was an output at the start, and making the sound hasn't failed since. It
    // stays true while the output changes, or there is none for a while, when the sound goes on unheard.
    [[nodiscard]] bool available() const;

    // Starts the sound. It can play many times over itself. Nothing starts while the sound isn't available(),
    // and the handle is then an empty one.
    sound_handle play(const Sound& sound, const play_settings& settings);

    // A sound that has already ended, or one stopped before, is left as it is. Stopped sounds fade out over a few
    // milliseconds rather than cut off, which would click.
    void stop(sound_handle sound);
    void stop_sounds();

    // Starts the music, in place of any already playing, which fades out as stopped music does.
    void play_music(const Music& music, const music_settings& settings);
    void stop_music();

    // Changes the playing music's own volume, which music_settings gave it, and fades to it as the volumes below
    // do. Music started later plays at its own settings' volume. Music fading out after being stopped or replaced
    // keeps the volume it had.
    void set_music_track_volume(float volume);

    // Whether music was asked to play and hasn't ended or been stopped since, nor the sound stopped for good.
    [[nodiscard]] bool music_playing() const;

    // Changes take a moment to fade in, so dragging a volume slider doesn't crackle.
    void set_volume(float volume);
    void set_sound_volume(float volume);
    void set_music_volume(float volume);

    [[nodiscard]] float volume() const;
    [[nodiscard]] float sound_volume() const;
    [[nodiscard]] float music_volume() const;

    // Silences everything, fading out and back in as volume changes do, without changing the volumes above.
    void set_muted(bool muted);
    [[nodiscard]] bool muted() const;

private:
    // A voice's fade out once it is stopped, so it ends at silence rather than mid-wave with a click.
    struct stop_fade
    {
        bool stopping { };

        // How many more output frames it plays, fading, once stopping.
        std::size_t frames_left { };
    };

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

        stop_fade fade;
    };

    struct music_voice
    {
        std::unique_ptr<VorbisDecoder> decoder;

        // From the track's channels to at most stereo, and each packet's frames as decoded, before that.
        StereoDownmix      downmix;
        std::vector<float> decoded;

        // Decoded frames, mixed down, from the oldest not yet dropped, where between them it is, and how far it
        // moves for each output frame.
        std::vector<float> frames;
        double             position { };
        double             step     { };

        // The volume asked for, and the one its last buffer ended at, which the next fades from.
        float volume        { };
        float played_volume { };

        bool loop { };

        stop_fade fade;
    };

    // What the other threads ask of the audio thread, carried out in the order asked.
    struct stop_voice
    {
        std::uint64_t id { };
    };

    struct stop_all_voices
    {
    };

    // Plays the music in place of any playing, or stops it when there is none.
    struct change_music
    {
        std::optional<music_voice> music;
    };

    // The playing music's own volume.
    struct change_music_volume
    {
        float volume { };
    };

    using command = std::variant<voice, stop_voice, stop_all_voices, change_music, change_music_volume>;

    // Leaves the command for the audio thread, under the lock. Its caller holds the lock.
    void send(command&& command);

    // Fills the frames with everything playing, called on the audio thread.
    void render(std::span<float> output);

    // Carries out the commands taken from the other threads, on the audio thread, and empties them.
    void carry_out(std::vector<command>& commands);

    void mix_voice(voice& voice, std::span<float> output) const;

    // Returns false when the music has ended.
    bool mix_music(music_voice& music, std::span<float> output) const;

    // Starts the fade out, unless it has already started.
    void start_fade(stop_fade& fade) const;

    // The volume for a voice's next frame: 1 until it is stopping, then less each frame. Nothing once it has
    // faded out, when the voice ends.
    [[nodiscard]] std::optional<float> next_fade_volume(stop_fade& fade) const;

    // How many output frames a fade out takes.
    [[nodiscard]] std::size_t fade_frames() const;

    // Each side's volume for a pan, keeping the sound as loud across the middle.
    [[nodiscard]] static std::pair<float, float> pan_volumes(float volume, float pan);

    // The volume, from 0 to 16, or 0 if it isn't a finite number.
    [[nodiscard]] static float checked_volume(float volume);

    // Each of the levels as checked_volume gives it.
    [[nodiscard]] static volume_levels checked_volumes(const volume_levels& volumes);

    // Guards what the audio thread shares with the others, below. Only quick work is done while it is held: the
    // others leave commands and set the volumes, and the audio thread takes them. Windows locks don't pass a
    // thread's priority on to the one holding them, so slow work under it would hold up the audio thread.
    mutable std::mutex m_mutex;

    volume_levels        m_volumes;
    bool                 m_muted { };
    std::vector<command> m_commands;
    std::uint64_t        m_next_id { 1 };
    bool                 m_music_playing { };

    // Counts play_music and stop_music calls, so the audio thread can tell whether the music it saw end is still
    // the music last asked for.
    std::uint64_t m_music_changes { };

    // From here on, only the audio thread's, which it uses without the lock.

    // The commands it took last, swapped with m_commands each buffer, so neither side allocates under the lock
    // once both have grown.
    std::vector<command> m_taken_commands;

    // The volumes it last played at, which it fades from to the ones asked for over each buffer.
    volume_levels m_played_volumes;

    // The sounds and the music mixed apart, at full volume, before their volumes, kept to save making them again.
    std::vector<float> m_sound_mix;
    std::vector<float> m_music_mix;

    std::vector<voice>         m_voices;
    std::optional<music_voice> m_music;

    // Music stopped or replaced, playing on until it has faded out.
    std::vector<music_voice> m_fading_music;

    int m_sample_rate { };

    // Last, so its thread stops first.
    std::unique_ptr<platform::AudioDevice> m_device;
};
