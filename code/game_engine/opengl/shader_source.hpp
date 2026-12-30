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

    // Which file each source number in the compiler's log is, or empty if nothing is included. The log numbers the
    // shader's own lines as source 0, and each included file's as 1, 2 and so on.
    [[nodiscard]] std::string numbering() const;

private:
    std::string m_text;

    // The names of the files it included, in order.
    std::vector<std::string> m_included;
};
