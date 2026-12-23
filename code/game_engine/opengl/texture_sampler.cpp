#include "texture_sampler.hpp"

TextureSampler::TextureSampler(const OpenGLFunctions& opengl, const settings& settings)
    : OpenGLObject(opengl)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create texture sampler");
    }

    const bool nearest = settings.filter == graphics::opengl::texture_sampler_filter::nearest;

    // Minifying is drawing the texture smaller than its size, magnifying is drawing it larger. Only minifying
    // uses the mipmaps. A texture without mipmaps has just one level, which is then the closest one, so these
    // filters work for it as well.
    opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_MIN_FILTER, nearest ? graphics::opengl::GL_NEAREST_MIPMAP_NEAREST : graphics::opengl::GL_LINEAR_MIPMAP_LINEAR);
    opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_MAG_FILTER, static_cast<graphics::opengl::GLint>(std::to_underlying(settings.filter)));

    const auto wrap = static_cast<graphics::opengl::GLint>(std::to_underlying(settings.wrap));

    opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_WRAP_S, wrap);
    opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_WRAP_T, wrap);

    if (settings.compare_depth)
    {
        opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_COMPARE_MODE, graphics::opengl::GL_COMPARE_REF_TO_TEXTURE);
        opengl.sampler_parameter_i(id(), graphics::opengl::GL_TEXTURE_COMPARE_FUNC, graphics::opengl::GL_LEQUAL);
    }
}

void TextureSampler::bind(const graphics::opengl::GLuint unit) const
{
    opengl().bind_sampler(unit, id());
}

graphics::opengl::GLuint TextureSampler::create(const OpenGLFunctions& opengl)
{
    graphics::opengl::GLuint id = 0;
    opengl.create_samplers(1, &id);

    return id;
}

void TextureSampler::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_samplers(1, &id);
}
