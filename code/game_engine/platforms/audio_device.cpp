#include "audio_device.hpp"

using Microsoft::WRL::ComPtr;

namespace
{
    // WASAPI counts time in units of 100 nanoseconds.
    constexpr double UNITS_PER_SECOND = 10'000'000.0;

    // How long the thread waits for the output to want more before checking whether to stop, and whether the
    // output is still there.
    constexpr DWORD WAIT_MILLISECONDS = 200;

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

    // An event the output sets when it wants more sound.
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
        // In this order, so they go in the other: the output's objects are released while COM is still started
        // on this thread, and before the event they signal is closed.
        std::optional<ComScope> com;
        std::optional<Event>    event;

        ComPtr<IAudioClient>       client;
        ComPtr<IAudioRenderClient> render_client;
        UINT32                     buffer_frames = 0;

        try
        {
            com.emplace();
            event.emplace();

            ComPtr<IMMDeviceEnumerator> enumerator;
            check(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator)), "list the outputs");

            ComPtr<IMMDevice> device;
            check(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device), "find the default output");
            check(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(client.GetAddressOf())), "open the output");

            // The output's own rate, so Windows only has to convert the sample format, not resample.
            WAVEFORMATEX* mix_format = nullptr;
            check(client->GetMixFormat(&mix_format), "read the output's format");

            const auto sample_rate = static_cast<int>(mix_format->nSamplesPerSec);
            CoTaskMemFree(mix_format);

            WAVEFORMATEXTENSIBLE format { };

            format.Format.wFormatTag           = WAVE_FORMAT_EXTENSIBLE;
            format.Format.nChannels            = CHANNELS;
            format.Format.nSamplesPerSec       = static_cast<DWORD>(sample_rate);
            format.Format.wBitsPerSample       = 32;
            format.Format.nBlockAlign          = CHANNELS * sizeof(float);
            format.Format.nAvgBytesPerSec      = format.Format.nSamplesPerSec * format.Format.nBlockAlign;
            format.Format.cbSize               = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
            format.Samples.wValidBitsPerSample = 32;
            format.dwChannelMask               = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
            format.SubFormat                   = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

            const auto  latency = static_cast<REFERENCE_TIME>(m_settings.latency.count() * UNITS_PER_SECOND);
            const DWORD flags   = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

            check(client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, latency, 0, &format.Format, nullptr), "set up the output");
            check(client->SetEventHandle(event->handle()), "set up the output's event");
            check(client->GetBufferSize(&buffer_frames), "read the output's buffer size");
            check(client->GetService(IID_PPV_ARGS(&render_client)), "get the output's buffer");

            // Silence first, so the output has something while the first sound is made.
            BYTE* buffer = nullptr;
            check(render_client->GetBuffer(buffer_frames, &buffer), "fill the output's buffer");
            check(render_client->ReleaseBuffer(buffer_frames, AUDCLNT_BUFFERFLAGS_SILENT), "fill the output's buffer");

            check(client->Start(), "start the output");

            m_running = true;
            opened.set_value(sample_rate);
        }
        catch (...)
        {
            opened.set_exception(std::current_exception());
            return;
        }

        // The audio thread runs ahead of others, so the sound doesn't break up when the app is busy.
        DWORD  task_index = 0;
        HANDLE task       = AvSetMmThreadCharacteristicsW(L"Games", &task_index);

        while (!stop.stop_requested())
        {
            const bool buffer_ready = WaitForSingleObject(event->handle(), WAIT_MILLISECONDS) == WAIT_OBJECT_0;

            UINT32 padding = 0;

            // Fails when the output goes away, such as headphones unplugged. Asked after a wait that timed out too,
            // as the output's event isn't promised to fire again once it has gone, and only a call to it says so.
            if (FAILED(client->GetCurrentPadding(&padding)))
            {
                std::println(stderr, "The audio output stopped, so there will be no sound");
                break;
            }

            if (!buffer_ready)
            {
                continue;
            }

            const UINT32 frames = buffer_frames - padding;

            if (frames == 0)
            {
                continue;
            }

            BYTE* buffer = nullptr;

            if (FAILED(render_client->GetBuffer(frames, &buffer)))
            {
                break;
            }

            // An exception leaving this thread would end the whole process. Instead the output gets silence and
            // stops, as when it goes away.
            try
            {
                m_render(std::span<float> { reinterpret_cast<float*>(buffer), static_cast<std::size_t>(frames) * CHANNELS });
            }
            catch (const std::exception& exception)
            {
                render_client->ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
                std::println(stderr, "Making the sound failed, so there will be no sound: {}", exception.what());
                break;
            }
            catch (...)
            {
                render_client->ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
                std::println(stderr, "Making the sound failed, so there will be no sound");
                break;
            }

            render_client->ReleaseBuffer(frames, 0);
        }

        m_running = false;

        client->Stop();

        if (task != nullptr)
        {
            AvRevertMmThreadCharacteristics(task);
        }
    }
}
