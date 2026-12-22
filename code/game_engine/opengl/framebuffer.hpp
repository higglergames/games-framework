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
    static constexpr graphics::opengl::GLuint MAX_COLOR_ATTACHMENTS = 8;

    explicit Framebuffer(const OpenGLFunctions& opengl);

    // Sends the fragment shader's output at layout(location = index) into this image. Throws for a depth format,
    // or for an image of a different size than those already attached. A texture must be made without mipmaps, as
    // only its largest level is drawn into.
    void attach_color(graphics::opengl::GLuint index, const Texture& texture);
    void attach_color(graphics::opengl::GLuint index, const Renderbuffer& renderbuffer);

    // Uses this image as the depth buffer, and also as the stencil buffer for the Depth24Stencil8 formats.
    // Throws for a color format, or for an image of a different size than those already attached. A texture must be
    // made without mipmaps, as for attach_color.
    void attach_depth(const Texture& texture);
    void attach_depth(const Renderbuffer& renderbuffer);

    // Throws, naming the problem, unless the framebuffer can be drawn into. Call it once everything is attached.
    void check_complete() const;

    // Draws into this framebuffer from now on, with the viewport covering all of it.
    void bind() const;

    // Draws into the window again, with the viewport covering width x height.
    static void bind_window(const OpenGLFunctions& opengl, graphics::opengl::GLsize width, graphics::opengl::GLsize height);

    // Copies the lowest color attachment into target's color attachments, stretched to target's size. From a
    // multisampled framebuffer into one that isn't, it averages the samples into one color per pixel, and the other
    // way round, every sample gets the pixel's color. Throws if both are multisampled with different numbers of
    // samples, or if either is and the sizes differ, as OpenGL can't blit those.
    //
    // Colors are converted between linear and sRGB images. For that it turns GL_FRAMEBUFFER_SRGB on and leaves it
    // on, so apply a PipelineState before drawing again.
    void blit_to(const Framebuffer& target) const;

    // Like blit_to, into the window, whose drawing area is width x height. If the window is multisampled, a
    // multisampled framebuffer needs the same number of samples as it.
    void blit_to_window(graphics::opengl::GLsize width, graphics::opengl::GLsize height) const;

    // The size of the attachments, or 0 x 0 before anything is attached.
    [[nodiscard]] graphics::opengl::GLsize width() const;
    [[nodiscard]] graphics::opengl::GLsize height() const;

private:
    friend class OpenGLObject<Framebuffer>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);

    // Checks the index and the size of the image, and remembers the size and that the index is used.
    void prepare_color(graphics::opengl::GLuint index, graphics::opengl::GLsize width, graphics::opengl::GLsize height);
    void prepare_size(graphics::opengl::GLsize width, graphics::opengl::GLsize height);

    // Points the fragment shader's outputs at the attached colors, and the blit source at the lowest one.
    void update_draw_buffers();

    void blit(graphics::opengl::GLuint target, graphics::opengl::GLsize target_width, graphics::opengl::GLsize target_height) const;

    // How many samples per pixel framebuffer has, or 0 if it isn't multisampled. Framebuffer 0 is the window.
    [[nodiscard]] graphics::opengl::GLint samples_of(graphics::opengl::GLuint framebuffer) const;

    std::array<bool, MAX_COLOR_ATTACHMENTS> m_color_attached { };

    graphics::opengl::GLsize m_width  { };
    graphics::opengl::GLsize m_height { };
};
