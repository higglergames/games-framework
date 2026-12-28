#include "window_context.hpp"

#include "core/logger.hpp"
#include "graphics/opengl/constants.hpp"

namespace platform
{
    // WGL_ARB_pixel_format, WGL_ARB_multisample, WGL_ARB_framebuffer_sRGB, WGL_ARB_create_context and
    // WGL_ARB_create_context_profile
    // (the Windows SDK has no wglext.h).
    constexpr int WGL_DRAW_TO_WINDOW_ARB    = 0x2001;
    constexpr int WGL_ACCELERATION_ARB      = 0x2003;
    constexpr int WGL_SUPPORT_OPENGL_ARB    = 0x2010;
    constexpr int WGL_DOUBLE_BUFFER_ARB     = 0x2011;
    constexpr int WGL_PIXEL_TYPE_ARB        = 0x2013;
    constexpr int WGL_COLOR_BITS_ARB        = 0x2014;
    constexpr int WGL_DEPTH_BITS_ARB        = 0x2022;
    constexpr int WGL_STENCIL_BITS_ARB      = 0x2023;
    constexpr int WGL_FULL_ACCELERATION_ARB = 0x2027;
    constexpr int WGL_TYPE_RGBA_ARB         = 0x202B;
    constexpr int WGL_SAMPLE_BUFFERS_ARB    = 0x2041;
    constexpr int WGL_SAMPLES_ARB           = 0x2042;

    constexpr int WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB = 0x20A9;

    constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB    = 0x2091;
    constexpr int WGL_CONTEXT_MINOR_VERSION_ARB    = 0x2092;
    constexpr int WGL_CONTEXT_FLAGS_ARB            = 0x2094;
    constexpr int WGL_CONTEXT_DEBUG_BIT_ARB        = 0x0001;
    constexpr int WGL_CONTEXT_PROFILE_MASK_ARB     = 0x9126;
    constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;

    // How many of the screen's refreshes each SwapBuffers waits for (WGL_EXT_swap_control): 1 shows a frame at
    // each one, and so never draws faster than the screen shows them.
    constexpr int SWAP_INTERVAL = 1;

    WindowContext::WindowContext(const Window& window, const int major_version, const int minor_version, const int samples, const bool debug)
        : m_window(window.handle())
    {
        const wgl_functions wgl = load_wgl_functions();

        // The window class uses CS_OWNDC, so this device context stays valid for the window's lifetime.
        m_device_context = GetDC(m_window);

        if (m_device_context == nullptr)
        {
            throw std::runtime_error("Failed to get the window's device context");
        }

        try
        {
            set_pixel_format(m_device_context, wgl, samples);
            m_context = create_context(m_device_context, wgl, major_version, minor_version, debug);
        }
        catch (...)
        {
            ReleaseDC(m_window, m_device_context);
            throw;
        }

        // Needs the context current, which it is now.
        turn_on_vsync();
    }

    WindowContext::~WindowContext()
    {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(m_context);
        ReleaseDC(m_window, m_device_context);
    }

    void WindowContext::swap_buffers() const
    {
        SwapBuffers(m_device_context);
    }

    void WindowContext::turn_on_vsync()
    {
        // Some drivers return 1, 2, 3 or -1 instead of nullptr for a missing function.
        const PROC address = wglGetProcAddress("wglSwapIntervalEXT");
        const auto value   = reinterpret_cast<std::intptr_t>(address);

        if (value == 0 || value == 1 || value == 2 || value == 3 || value == -1)
        {
            core::Logger::info("The OpenGL driver doesn't support WGL_EXT_swap_control, so frames aren't held to the screen's refresh rate");
            return;
        }

        const auto swap_interval = reinterpret_cast<BOOL (WINAPI*)(int interval)>(address);

        if (swap_interval(SWAP_INTERVAL) == FALSE)
        {
            core::Logger::info("Failed to turn on vertical sync (error {}), so frames aren't held to the screen's refresh rate", GetLastError());
        }
    }

    WindowContext::wgl_functions WindowContext::load_wgl_functions()
    {
        const HWND dummy_window = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);

        if (dummy_window == nullptr)
        {
            throw std::runtime_error(std::format("Failed to create the temporary OpenGL window (error {})", GetLastError()));
        }

        const HDC dummy_device_context = GetDC(dummy_window);
        HGLRC     dummy_context        = nullptr;

        const auto clean_up = [&]
        {
            wglMakeCurrent(nullptr, nullptr);

            if (dummy_context != nullptr)
            {
                wglDeleteContext(dummy_context);
            }

            ReleaseDC(dummy_window, dummy_device_context);
            DestroyWindow(dummy_window);
        };

        constexpr PIXELFORMATDESCRIPTOR pixel_format_descriptor
        {
            .nSize      = sizeof(PIXELFORMATDESCRIPTOR),
            .nVersion   = 1,
            .dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
            .iPixelType = PFD_TYPE_RGBA,
            .cColorBits = 32,
            .iLayerType = PFD_MAIN_PLANE
        };

        const int pixel_format = ChoosePixelFormat(dummy_device_context, &pixel_format_descriptor);

        if (pixel_format == 0 || SetPixelFormat(dummy_device_context, pixel_format, &pixel_format_descriptor) == FALSE)
        {
            const DWORD error = GetLastError();
            clean_up();
            throw std::runtime_error(std::format("Failed to set the temporary pixel format (error {})", error));
        }

        dummy_context = wglCreateContext(dummy_device_context);

        if (dummy_context == nullptr || wglMakeCurrent(dummy_device_context, dummy_context) == FALSE)
        {
            const DWORD error = GetLastError();
            clean_up();
            throw std::runtime_error(std::format("Failed to create the temporary OpenGL context (error {})", error));
        }

        const wgl_functions wgl
        {
            .choose_pixel_format    = reinterpret_cast<decltype(wgl_functions::choose_pixel_format)>(wglGetProcAddress("wglChoosePixelFormatARB")),
            .create_context_attribs = reinterpret_cast<decltype(wgl_functions::create_context_attribs)>(wglGetProcAddress("wglCreateContextAttribsARB"))
        };

        clean_up();

        if (wgl.choose_pixel_format == nullptr || wgl.create_context_attribs == nullptr)
        {
            throw std::runtime_error("The OpenGL driver does not support WGL_ARB_pixel_format and WGL_ARB_create_context");
        }

        return wgl;
    }

    void WindowContext::set_pixel_format(const HDC device_context, const wgl_functions& wgl, const int samples)
    {
        std::vector<int> attributes
        {
            WGL_DRAW_TO_WINDOW_ARB, graphics::opengl::GL_TRUE,
            WGL_SUPPORT_OPENGL_ARB, graphics::opengl::GL_TRUE,
            WGL_DOUBLE_BUFFER_ARB,  graphics::opengl::GL_TRUE,
            WGL_ACCELERATION_ARB,   WGL_FULL_ACCELERATION_ARB,
            WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
            WGL_COLOR_BITS_ARB,     32,
            WGL_DEPTH_BITS_ARB,     24,
            WGL_STENCIL_BITS_ARB,   8,

            // Lets the framebuffer turn the linear colors the shaders write into sRGB, once GL_FRAMEBUFFER_SRGB is on.
            WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB, graphics::opengl::GL_TRUE
        };

        if (samples > 1)
        {
            attributes.insert(attributes.end(), { WGL_SAMPLE_BUFFERS_ARB, graphics::opengl::GL_TRUE, WGL_SAMPLES_ARB, samples });
        }

        attributes.push_back(0);

        int  pixel_format = 0;
        UINT format_count = 0;

        if (wgl.choose_pixel_format(device_context, attributes.data(), nullptr, 1, &pixel_format, &format_count) == FALSE || format_count == 0)
        {
            throw std::runtime_error(std::format("No sRGB pixel format with {} samples per pixel is available", samples));
        }

        PIXELFORMATDESCRIPTOR pixel_format_descriptor { };
        DescribePixelFormat(device_context, pixel_format, sizeof(PIXELFORMATDESCRIPTOR), &pixel_format_descriptor);

        if (SetPixelFormat(device_context, pixel_format, &pixel_format_descriptor) == FALSE)
        {
            throw std::runtime_error(std::format("Failed to set pixel format (error {})", GetLastError()));
        }
    }

    HGLRC WindowContext::create_context(const HDC device_context, const wgl_functions& wgl, const int major_version, const int minor_version, const bool debug)
    {
        const int attributes[]
        {
            WGL_CONTEXT_MAJOR_VERSION_ARB, major_version,
            WGL_CONTEXT_MINOR_VERSION_ARB, minor_version,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            WGL_CONTEXT_FLAGS_ARB,         debug ? WGL_CONTEXT_DEBUG_BIT_ARB : 0,
            0
        };

        const HGLRC context = wgl.create_context_attribs(device_context, nullptr, attributes);

        if (context == nullptr || wglMakeCurrent(device_context, context) == FALSE)
        {
            const DWORD error = GetLastError();

            if (context != nullptr)
            {
                wglDeleteContext(context);
            }

            throw std::runtime_error(std::format("Failed to create OpenGL {}.{} core {}context (error {})", major_version, minor_version, debug ? "debug " : "", error));
        }

        return context;
    }
}
