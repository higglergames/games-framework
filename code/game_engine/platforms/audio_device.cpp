#include "audio_device.hpp"

#include "core/logger.hpp"

using Microsoft::WRL::ComPtr;

namespace
{
    // WASAPI counts time in units of 100 nanoseconds.
    constexpr double UNITS_PER_SECOND = 10'000'000.0;

    // How long the thread waits for the output to want more before checking whether to stop, and whether the
    // output is still there.
    constexpr DWORD WAIT_MILLISECONDS = 200;

    // How often the thread tries to open an output again while there is none, besides when Windows says the
    // default output changed.
    constexpr std::chrono::seconds RETRY_INTERVAL { 2 };

    // The most sound made at once while there is no output. The clock goes on while the PC sleeps, so there could
    // otherwise be hours of it to make when it wakes.
    constexpr std::chrono::seconds LONGEST_CATCH_UP { 1 };

    void check(const HRESULT result, const std::string_view action)
    {
        if (FAILED(result))
        {
            throw std::runtime_error(std::format("Couldn't {} for audio (error 0x{:08X})", action, static_cast<std::uint32_t>(result)));
        }
    }

    // COM on this thread, for as long as it lives.
    class ComScope
    {
    public:
        ComScope()
        {
            check(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "start COM");
        }

        ~ComScope()
        {
            CoUninitialize();
        }

        ComScope(const ComScope&)            = delete;
        ComScope& operator=(const ComScope&) = delete;
    };

    // An event that resets once a wait has seen it.
    class Event
    {
    public:
        Event()
            : m_handle(CreateEventW(nullptr, FALSE, FALSE, nullptr))
        {
            if (m_handle == nullptr)
            {
                throw std::runtime_error("Couldn't make an event for audio");
            }
        }

        ~Event()
        {
            CloseHandle(m_handle);
        }

        Event(const Event&)            = delete;
        Event& operator=(const Event&) = delete;

        [[nodiscard]] HANDLE handle() const
        {
            return m_handle;
        }

    private:
        HANDLE m_handle { };
    };

    // Sets an event when Windows picks another default output, such as when headphones are plugged in, or when
    // there was none and one is added. It lives on the audio thread's stack, so it isn't counted.
    class DefaultOutputWatcher final : public IMMNotificationClient
    {
    public:
        explicit DefaultOutputWatcher(const HANDLE changed)
            : m_changed(changed)
        {
        }

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** const object) override
        {
            if (id == __uuidof(IUnknown) || id == __uuidof(IMMNotificationClient))
            {
                *object = static_cast<IMMNotificationClient*>(this);
                return S_OK;
            }

            *object = nullptr;
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override
        {
            return 1;
        }

        ULONG STDMETHODCALLTYPE Release() override
        {
            return 1;
        }

        // The output opened is the default for eConsole, so only that role's changes matter.
        HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(const EDataFlow flow, const ERole role, LPCWSTR) override
        {
            if (flow == eRender && role == eConsole)
            {
                SetEvent(m_changed);
            }

            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override
        {
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override
        {
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override
        {
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override
        {
            return S_OK;
        }

    private:
        HANDLE m_changed { };
    };

    // Has the watcher told of changes to the default output, for as long as it lives.
    class WatcherRegistration
    {
    public:
        WatcherRegistration(IMMDeviceEnumerator& enumerator, DefaultOutputWatcher& watcher)
            : m_enumerator(enumerator)
            , m_watcher(watcher)
        {
            check(m_enumerator.RegisterEndpointNotificationCallback(&m_watcher), "watch the default output");
        }

        ~WatcherRegistration()
        {
            m_enumerator.UnregisterEndpointNotificationCallback(&m_watcher);
        }

        WatcherRegistration(const WatcherRegistration&)            = delete;
        WatcherRegistration& operator=(const WatcherRegistration&) = delete;

    private:
        IMMDeviceEnumerator&  m_enumerator;
        DefaultOutputWatcher& m_watcher;
    };

    // The default output, opened in shared mode for float stereo and started, until it is destroyed.
    class Output
    {
    public:
        // At the output's own rate when sample_rate is nothing, so Windows only has to convert the sample format.
        // Otherwise at that rate, which Windows converts to the output's, so a new output plays what was made for
        // the first one. The output sets the event when it wants more. Throws if there is no output.
        Output(IMMDeviceEnumerator& enumerator, const HANDLE event, const std::optional<int> sample_rate, const std::chrono::duration<float> latency)
        {
            constexpr int CHANNELS = platform::AudioDevice::CHANNELS;

            ComPtr<IMMDevice> device;
            check(enumerator.GetDefaultAudioEndpoint(eRender, eConsole, &device), "find the default output");
            check(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(m_client.GetAddressOf())), "open the output");

            if (sample_rate)
            {
                m_sample_rate = *sample_rate;
            }
            else
            {
                WAVEFORMATEX* mix_format = nullptr;
                check(m_client->GetMixFormat(&mix_format), "read the output's format");

                m_sample_rate = static_cast<int>(mix_format->nSamplesPerSec);
                CoTaskMemFree(mix_format);
            }

            WAVEFORMATEXTENSIBLE format { };

            format.Format.wFormatTag           = WAVE_FORMAT_EXTENSIBLE;
            format.Format.nChannels            = CHANNELS;
            format.Format.nSamplesPerSec       = static_cast<DWORD>(m_sample_rate);
            format.Format.wBitsPerSample       = 32;
            format.Format.nBlockAlign          = CHANNELS * sizeof(float);
            format.Format.nAvgBytesPerSec      = format.Format.nSamplesPerSec * format.Format.nBlockAlign;
            format.Format.cbSize               = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
            format.Samples.wValidBitsPerSample = 32;
            format.dwChannelMask               = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
            format.SubFormat                   = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

            const auto  buffer_time = static_cast<REFERENCE_TIME>(latency.count() * UNITS_PER_SECOND);
            const DWORD flags       = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

            check(m_client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, buffer_time, 0, &format.Format, nullptr), "set up the output");
            check(m_client->SetEventHandle(event), "set up the output's event");
            check(m_client->GetBufferSize(&m_buffer_frames), "read the output's buffer size");
            check(m_client->GetService(IID_PPV_ARGS(&m_render_client)), "get the output's buffer");

            // Silence first, so the output has something while the first sound is made.
            BYTE* buffer = nullptr;
            check(m_render_client->GetBuffer(m_buffer_frames, &buffer), "fill the output's buffer");
            check(m_render_client->ReleaseBuffer(m_buffer_frames, AUDCLNT_BUFFERFLAGS_SILENT), "fill the output's buffer");

            check(m_client->Start(), "start the output");
        }

        ~Output()
        {
            m_client->Stop();
        }

        Output(const Output&)            = delete;
        Output& operator=(const Output&) = delete;

        [[nodiscard]] int sample_rate() const
        {
            return m_sample_rate;
        }

        // Has render fill the room the output has. False when the output has gone, such as headphones
        // unplugged: every call to it then fails. An exception from render leaves the room silent and goes on.
        [[nodiscard]] bool fill(const platform::AudioDevice::render_function& render)
        {
            UINT32 padding = 0;

            if (FAILED(m_client->GetCurrentPadding(&padding)))
            {
                return false;
            }

            const UINT32 frames = m_buffer_frames - padding;

            if (frames == 0)
            {
                return true;
            }

            BYTE* buffer = nullptr;

            if (FAILED(m_render_client->GetBuffer(frames, &buffer)))
            {
                return false;
            }

            try
            {
                render(std::span<float> { reinterpret_cast<float*>(buffer), static_cast<std::size_t>(frames) * platform::AudioDevice::CHANNELS });
            }
            catch (...)
            {
                m_render_client->ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
                throw;
            }

            return SUCCEEDED(m_render_client->ReleaseBuffer(frames, 0));
        }

    private:
        ComPtr<IAudioClient>       m_client;
        ComPtr<IAudioRenderClient> m_render_client;
        UINT32                     m_buffer_frames { };
        int                        m_sample_rate   { };
    };
}

namespace platform
{
    AudioDevice::AudioDevice(render_function render, const settings& settings)
        : m_render(std::move(render))
        , m_settings(settings)
    {
        std::promise<int> opened;
        std::future<int>  sample_rate = opened.get_future();

        m_thread = std::jthread { [this, opened = std::move(opened)](const std::stop_token stop) mutable { run(stop, std::move(opened)); } };

        // Rethrows here if the thread couldn't open the output.
        m_sample_rate = sample_rate.get();
    }

    AudioDevice::~AudioDevice()
    {
        m_thread.request_stop();
    }

    int AudioDevice::sample_rate() const
    {
        return m_sample_rate;
    }

    bool AudioDevice::running() const
    {
        return m_running;
    }

    void AudioDevice::run(const std::stop_token stop, std::promise<int> opened)
    {
        // In this order, so they go in the other: the output stops before the watcher is unregistered, and all
        // the COM objects are released while COM is still started on this thread, and before the events they
        // signal are closed.
        std::optional<ComScope>             com;
        std::optional<Event>                wants_more;
        std::optional<Event>                default_changed;
        ComPtr<IMMDeviceEnumerator>         enumerator;
        std::optional<DefaultOutputWatcher> watcher;
        std::optional<WatcherRegistration>  registration;
        std::optional<Output>               output;

        try
        {
            com.emplace();
            wants_more.emplace();
            default_changed.emplace();

            check(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator)), "list the outputs");

            watcher.emplace(default_changed->handle());
            registration.emplace(*enumerator.Get(), *watcher);

            output.emplace(*enumerator.Get(), wants_more->handle(), std::nullopt, m_settings.latency);

            m_running = true;
            opened.set_value(output->sample_rate());
        }
        catch (...)
        {
            opened.set_exception(std::current_exception());
            return;
        }

        // Every output after the first plays at the first one's rate, which the render function makes sound for.
        const int sample_rate = output->sample_rate();

        // Why there is no output, as last logged, or empty while there is one. It is tried again every
        // RETRY_INTERVAL, and the same reason each time would bury the rest of the log.
        std::string logged_reason;

        // Opens the default output again, or leaves none if there is none.
        const auto reopen = [&]
        {
            output.reset();

            try
            {
                output.emplace(*enumerator.Get(), wants_more->handle(), sample_rate, m_settings.latency);

                core::Logger::info("Playing audio through the default output again");
                logged_reason.clear();
            }
            catch (const std::exception& exception)
            {
                if (logged_reason != exception.what())
                {
                    core::Logger::error("{}, so there is no sound until there is an output", exception.what());
                    logged_reason = exception.what();
                }
            }
        };

        // While there is no output, the sound is still made, as fast as it would be played, and thrown away, so
        // sounds and music go on rather than wait and all start at once when an output comes back. After a gap
        // longer than LONGEST_CATCH_UP, such as the PC sleeping, they go on from about where they were.
        std::vector<float>                    unheard;
        std::chrono::steady_clock::time_point unheard_until = std::chrono::steady_clock::now();
        std::chrono::steady_clock::time_point last_retry    = unheard_until;

        // The audio thread runs ahead of others, so the sound doesn't break up when the app is busy.
        DWORD  task_index = 0;
        HANDLE task       = AvSetMmThreadCharacteristicsW(L"Games", &task_index);

        const std::array<HANDLE, 2> events { wants_more->handle(), default_changed->handle() };

        try
        {
            while (!stop.stop_requested())
            {
                const DWORD woke = WaitForMultipleObjects(static_cast<DWORD>(events.size()), events.data(), FALSE, WAIT_MILLISECONDS);

                const auto now = std::chrono::steady_clock::now();

                if (woke == WAIT_OBJECT_0 + 1)
                {
                    core::Logger::info("The default audio output changed");

                    reopen();
                    last_retry = now;
                }

                // Filled after a wait that timed out too, as an output that has gone isn't promised to set the event
                // again, and only a call to it says so.
                if (output && !output->fill(m_render))
                {
                    core::Logger::error("The audio output stopped");

                    reopen();
                    last_retry = now;
                }

                if (output)
                {
                    unheard_until = now;
                    continue;
                }

                if (now - last_retry >= RETRY_INTERVAL)
                {
                    reopen();
                    last_retry = now;
                }

                unheard_until = std::max(unheard_until, now - LONGEST_CATCH_UP);

                const auto frames = static_cast<std::size_t>(std::chrono::duration<double>(now - unheard_until).count() * sample_rate);

                if (frames > 0)
                {
                    unheard.resize(frames * CHANNELS);
                    m_render(unheard);

                    unheard_until += std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(static_cast<double>(frames) / sample_rate));
                }
            }
        }
        // An exception leaving this thread would end the whole process. Instead the sound stops.
        catch (const std::exception& exception)
        {
            core::Logger::error("Making the sound failed, so there will be no sound: {}", exception.what());
        }
        catch (...)
        {
            core::Logger::error("Making the sound failed, so there will be no sound");
        }

        m_running = false;

        output.reset();

        if (task != nullptr)
        {
            AvRevertMmThreadCharacteristics(task);
        }
    }
}
