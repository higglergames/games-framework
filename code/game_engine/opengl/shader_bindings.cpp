#include "shader_bindings.hpp"

std::string ShaderBindings::glsl_definitions()
{
    std::string definitions;

    for (const binding& binding : BLOCKS)
    {
        definitions += std::format("#define {} {}\n", binding.name, binding.index);
    }

    for (const binding& binding : STORAGE)
    {
        definitions += std::format("#define {} {}\n", binding.name, binding.index);
    }

    for (const binding& binding : UNITS)
    {
        definitions += std::format("#define {} {}\n", binding.name, binding.index);
    }

    return definitions;
}

UniformBlockClaim::UniformBlockClaim(const graphics::opengl::GLuint binding)
    : m_binding(binding)
{
    if (std::ranges::contains(claimed(), binding))
    {
        throw std::logic_error(std::format("Uniform block binding point {} is already used by another uniform buffer", binding));
    }

    claimed().push_back(binding);
}

UniformBlockClaim::~UniformBlockClaim()
{
    std::erase(claimed(), m_binding);
}

graphics::opengl::GLuint UniformBlockClaim::binding() const
{
    return m_binding;
}

std::vector<graphics::opengl::GLuint>& UniformBlockClaim::claimed()
{
    static std::vector<graphics::opengl::GLuint> bindings;

    return bindings;
}
