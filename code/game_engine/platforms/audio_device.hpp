#pragma once

namespace platform
{
    // The default audio output, through WASAPI in shared mode, so other apps keep playing too. It runs a thread
    // of its own that asks for samples whenever the output needs more, in 32-bit float stereo at the first
    // output's own rate, which Windows converts to the device's format.
    //
    // It follows the default output: when that output goes, such as headphones unplugged, or Windows picks
    // another, it opens the new default at the same rate. While there is none, it still asks for samples at that
    // rate, and drops them.
    class AudioDevice
    {
    public:
        // Fills the frames with sound: two floats, left then right, from -1 to 1, per frame. Called on the audio
        // thread, so it must be quick and take care sharing data with other threads.
        using render_function = std::function<void(std::span<float> frames)>;

        struct settings
        {
            // How much sound is queued ahead: more is safer against gaps, less makes sounds start sooner.
            std::chrono::duration<float> latency { 0.03f };
        };

        static constexpr auto CHANNELS = 2;

        // Opens the default output and starts asking for sound. Throws if there is no output at first or it can't
        // be opened.
        AudioDevice(render_function render, const settings& settings);

        // Stops the thread.
        ~AudioDevice();

        AudioDevice(const AudioDevice&)            = delete;
        AudioDevice& operator=(const AudioDevice&) = delete;

        // Frames per second.
        [[nodiscard]] int sample_rate() const;

        // False once the render function has thrown, which stops the sound for good. An output going away doesn't
        // make it false, as another is opened.
        [[nodiscard]] bool running() const;

    private:
        // The audio thread: opens the output, says how that went through opened, then renders until stopped,
        // opening the default output again when it changes. It owns the promise, so the constructor, which returns
        // as soon as the future is ready, can't destroy it while set_value is still running.
        void run(std::stop_token stop, std::promise<int> opened);

        render_function m_render;
        settings        m_settings;

        int               m_sample_rate { };
        std::atomic<bool> m_running     { };

        std::jthread m_thread;
    };
}
