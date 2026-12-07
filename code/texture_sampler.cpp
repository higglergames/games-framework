#include "texture_sampler.hpp"

TextureSampler::TextureSampler(const OpenGLFunctions& opengl, const settings& settings)
    : OpenGLObject(opengl)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create texture sampler");
    }

    const bool nearest = settings.filter == TextureFilter::Nearest;

    // Minifying is drawing the texture smaller than its size, magnifying is drawing it larger. Only minifying
    // uses the mipmaps. A texture without mipmaps has just one level, which is then the closest one, so these
    // filters work for it as well.
    opengl.sampler_parameter_i(id(), GL_TEXTURE_MIN_FILTER, nearest ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
    opengl.sampler_parameter_i(id(), GL_TEXTURE_MAG_FILTER, nearest ? GL_NEAREST : GL_LINEAR);

    opengl.sampler_parameter_i(id(), GL_TEXTURE_WRAP_S, static_cast<GLint>(settings.wrap));
    opengl.sampler_parameter_i(id(), GL_TEXTURE_WRAP_T, static_cast<GLint>(settings.wrap));

    if (settings.compare_depth)
    {
        opengl.sampler_parameter_i(id(), GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        opengl.sampler_parameter_i(id(), GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    }
}

void TextureSampler::bind(const GLuint unit) const
{
    opengl().bind_sampler(unit, id());
}

GLuint TextureSampler::create(const OpenGLFunctions& opengl)
{
    GLuint id = 0;
    opengl.create_samplers(1, &id);

    return id;
}

void TextureSampler::destroy(const OpenGLFunctions& opengl, const GLuint id)
{
    opengl.delete_samplers(1, &id);
}
