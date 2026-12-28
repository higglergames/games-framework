#include "fingerprint.hpp"

void Fingerprint::add(const std::span<const std::byte> data)
{
    for (const std::byte value : data)
    {
        m_hash = (m_hash ^ std::to_integer<std::uint64_t>(value)) * PRIME;
    }
}

void Fingerprint::add(const std::string_view text)
{
    add(std::as_bytes(std::span { text }));

    const std::uint64_t length = text.size();

    add(std::as_bytes(std::span { &length, 1 }));
}

std::string Fingerprint::to_string() const
{
    return std::format("{:016x}", m_hash);
}
