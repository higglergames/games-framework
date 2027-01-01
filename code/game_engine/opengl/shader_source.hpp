#pragma once

#include "files/text_file.hpp"

// A shader's source as the driver gets it: the file with the names of ShaderBindings defined after its #version line, and
// the files it includes in place of their #include lines.
class ShaderSource
{
public:
    // Throws if there is no #version line, or an included file can't be read or includes another.
    explicit ShaderSource(const TextFile& file);

    [[nodiscard]] const std::string& text() const;

private:
    std::string m_text;
};
