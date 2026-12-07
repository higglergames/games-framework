#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "renderbuffer.hpp"
#include "texture.hpp"

// Somewhere to draw other than the window: textures that shaders can read afterwards (for post-processing or
// shadow maps), or renderbuffers that are only copied on. Attach the images, check that it is complete, then
// bind it to draw into it. Every attachment needs the same size, and the same number of samples.
//
// It doesn't own its attachments, which must outlive it.
class Framebuffer : public OpenGLObject<Framebuffer>
{
public:
    // OpenGL guarantees at least this many color attachments.
    static constexpr GLuint MAX_COLOR_ATTACHMENTS = 8;

    explicit Framebuffer(const OpenGLFunctions& opengl);

    // Sends the fragment shader's output at layout(location = index) into this image. Throws for a depth format,
    // or for an image of a different size than those already attached.
    void attach_color(GLuint index, const Texture& texture);
    void attach_color(GLuint index, const Renderbuffer& renderbuffer);

    // Uses this image as the depth buffer, and also as the stencil buffer for the Depth24Stencil8 formats.
    // Throws for a color format, or for an image of a different size than those already attached.
    void attach_depth(const Texture& texture);
    void attach_depth(const Renderbuffer& renderbuffer);

    // Throws, naming the problem, unless the framebuffer can be drawn into. Call it once everything is attached.
    void check_complete() const;

    // Draws into this framebuffer from now on, with the viewport covering all of it.
    void bind() const;

    // Draws into the window again, with the viewport covering width x height.
    static void bind_window(const OpenGLFunctions& opengl, GLsizei width, GLsizei height);

    // Copies the lowest color attachment into target's color attachments, stretched to target's size. This also
    // averages the samples of a multisampled framebuffer into one color per pixel, which needs the same size.
    // Throws if target is multisampled, which OpenGL can't blit into, or if a multisampled framebuffer would be
    // stretched.
    void blit_to(const Framebuffer& target) const;

    // Like blit_to, into the window, whose drawing area is width x height. The window must then be created
    // without multisampling (samples 1), with the anti-aliasing done in a multisampled framebuffer instead.
    void blit_to_window(GLsizei width, GLsizei height) const;

    // The size of the attachments, or 0 x 0 before anything is attached.
    [[nodiscard]] GLsizei width() const;
    [[nodiscard]] GLsizei height() const;

private:
    friend class OpenGLObject<Framebuffer>;

    [[nodiscard]] static GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, GLuint id);

    // Checks the index and the size of the image, and remembers the size and that the index is used.
    void prepare_color(GLuint index, GLsizei width, GLsizei height);
    void prepare_size(GLsizei width, GLsizei height);

    // Points the fragment shader's outputs at the attached colors, and the blit source at the lowest one.
    void update_draw_buffers() const;

    void blit(GLuint target, GLsizei target_width, GLsizei target_height) const;

    // True if framebuffer has more than one sample per pixel. Framebuffer 0 is the window.
    [[nodiscard]] bool is_multisampled(GLuint framebuffer) const;

    std::array<bool, MAX_COLOR_ATTACHMENTS> m_color_attached { };

    GLsizei m_width  { };
    GLsizei m_height { };
};
