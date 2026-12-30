#include "shader_source.hpp"

#include "shader_bindings.hpp"

#include "core/utf8.hpp"

ShaderSource::ShaderSource(const TextFile& file)
{
    const std::string_view text = file.content();

    // GLSL needs #version before anything else, so the binding names go in right after that line. #line then
    // numbers the rest as in the file, so the compiler's errors point at the right lines.
    const std::size_t version_start = text.find("#version");

    if (version_start == std::string_view::npos)
    {
        throw std::runtime_error(std::format("Shader '{}' has no #version line", core::utf8::to_string(file.path())));
    }

    const std::size_t version_end = text.find('\n', version_start);
    std::size_t       line        = static_cast<std::size_t>(std::ranges::count(text.substr(0, version_start), '\n')) + 1;

    // Everything up to and including the #version line, with a line break added if the file ends there.
    m_text = version_end == std::string_view::npos ? std::format("{}\n", text) : std::string { text.substr(0, version_end + 1) };
    m_text += std::format("{}#line {} 0\n", ShaderBindings::glsl_definitions(), line + 1);

    std::string_view body = text.substr(version_end == std::string_view::npos ? text.size() : version_end + 1);

    // The rest a line at a time. Each line is kept or replaced by one line, or by a file that #line numbers on
    // its own, so the shader's lines keep their numbers.
    while (!body.empty())
    {
        ++line;

        const std::size_t      end     = body.find('\n');
        const std::string_view current = body.substr(0, end);

        body = end == std::string_view::npos ? std::string_view { } : body.substr(end + 1);

        const std::string_view directive = current.substr(std::min(current.find_first_not_of(" \t"), current.size()));

        if (directive.starts_with("#extension") && directive.contains("GL_GOOGLE_include_directive"))
        {
            m_text += '\n';
            continue;
        }

        if (!directive.starts_with("#include"))
        {
            m_text += current;
            m_text += '\n';
            continue;
        }

        const std::size_t open  = directive.find('"');
        const std::size_t close = open == std::string_view::npos ? open : directive.find('"', open + 1);

        if (close == std::string_view::npos || close == open + 1)
        {
            throw std::runtime_error(std::format("Shader '{}' has an #include without a \"file\" on line {}", core::utf8::to_string(file.path()), line));
        }

        const std::string_view name = directive.substr(open + 1, close - open - 1);
        const TextFile         included { file.path().parent_path() / core::utf8::to_path(name) };

        if (included.content().contains("#include"))
        {
            throw std::runtime_error(std::format("'{}', included by shader '{}', includes another file, which isn't supported", core::utf8::to_string(included.path()), core::utf8::to_string(file.path())));
        }

        m_included.emplace_back(name);

        m_text += std::format("#line 1 {}\n{}\n#line {} 0\n", m_included.size(), included.content(), line + 1);
    }
}

const std::string& ShaderSource::text() const
{
    return m_text;
}

std::string ShaderSource::numbering() const
{
    std::string numbering;

    for (std::size_t index = 0; index < m_included.size(); ++index)
    {
        numbering += std::format("{}source {} is {}", index == 0 ? "The log's source 0 is the shader, " : ", ", index + 1, m_included[index]);
    }

    return numbering;
}
