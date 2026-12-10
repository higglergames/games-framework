#include "shader_bindings.hpp"

std::string ShaderBindings::glsl_definitions()
{
    std::string definitions;

    for (const binding& binding : BLOCKS)
    {
        definitions += std::format("#define {} {}\n", binding.name, binding.index);
    }

    for (const binding& binding : UNITS)
    {
        definitions += std::format("#define {} {}\n", binding.name, binding.index);
    }

    return definitions;
}

UniformBlockClaim::UniformBlockClaim(const GLuint binding)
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

GLuint UniformBlockClaim::binding() const
{
    return m_binding;
}

std::vector<GLuint>& UniformBlockClaim::claimed()
{
    static std::vector<GLuint> bindings;

    return bindings;
}
