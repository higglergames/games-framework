#include "window_context.hpp"

#include <format>
#include <stdexcept>

namespace
{
    // WGL_ARB_create_context and WGL_ARB_create_context_profile (the Windows SDK has no wglext.h).
    constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB    = 0x2091;
    constexpr int WGL_CONTEXT_MINOR_VERSION_ARB    = 0x2092;
    constexpr int WGL_CONTEXT_PROFILE_MASK_ARB     = 0x9126;
    constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;

    using wgl_create_context_attribs_arb_t = HGLRC (WINAPI *)(HDC device_context, HGLRC share_context, const int* attributes);
}

WindowContext::WindowContext(const Window& window, int major_version, int minor_version)
    : m_window(window.handle())
{
    // The window class uses CS_OWNDC, so this device context stays valid for the window's lifetime.
    m_device_context = GetDC(m_window);

    if (m_device_context == nullptr)
    {
        throw std::runtime_error("Failed to get the window's device context");
    }

    try
    {
        set_pixel_format(m_device_context);
        m_context = create_context(m_device_context, major_version, minor_version);
    }
    catch (...)
    {
        ReleaseDC(m_window, m_device_context);
        throw;
    }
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

void WindowContext::set_pixel_format(HDC device_context)
{
    const PIXELFORMATDESCRIPTOR pixel_format_descriptor
    {
        .nSize        = sizeof(PIXELFORMATDESCRIPTOR),
        .nVersion     = 1,
        .dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        .iPixelType   = PFD_TYPE_RGBA,
        .cColorBits   = 32,
        .cDepthBits   = 24,
        .cStencilBits = 8,
        .iLayerType   = PFD_MAIN_PLANE,
    };

    const int pixel_format = ChoosePixelFormat(device_context, &pixel_format_descriptor);

    if (pixel_format == 0 || SetPixelFormat(device_context, pixel_format, &pixel_format_descriptor) == FALSE)
    {
        throw std::runtime_error(std::format("Failed to set pixel format (error {})", GetLastError()));
    }
}

HGLRC WindowContext::create_context(HDC device_context, int major_version, int minor_version)
{
    // A legacy context has to be current before wglGetProcAddress can load wglCreateContextAttribsARB.
    const HGLRC legacy_context = wglCreateContext(device_context);

    if (legacy_context == nullptr || wglMakeCurrent(device_context, legacy_context) == FALSE)
    {
        const DWORD error = GetLastError();

        if (legacy_context != nullptr)
        {
            wglDeleteContext(legacy_context);
        }

        throw std::runtime_error(std::format("Failed to create legacy OpenGL context (error {})", error));
    }

    const auto wgl_create_context_attribs_arb = reinterpret_cast<wgl_create_context_attribs_arb_t>(
        wglGetProcAddress("wglCreateContextAttribsARB"));

    HGLRC context = nullptr;

    if (wgl_create_context_attribs_arb != nullptr)
    {
        const int attributes[]
        {
            WGL_CONTEXT_MAJOR_VERSION_ARB, major_version,
            WGL_CONTEXT_MINOR_VERSION_ARB, minor_version,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0,
        };

        context = wgl_create_context_attribs_arb(device_context, nullptr, attributes);
    }

    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(legacy_context);

    if (context == nullptr || wglMakeCurrent(device_context, context) == FALSE)
    {
        const DWORD error = GetLastError();

        if (context != nullptr)
        {
            wglDeleteContext(context);
        }

        throw std::runtime_error(std::format("Failed to create OpenGL {}.{} core context (error {})", major_version, minor_version, error));
    }

    return context;
}
