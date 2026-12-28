#pragma once

namespace behaviour
{
    // What a behaviour tree's nodes know and share, by name: where the player was last seen, which door to open,
    // how many arrows are left. Each value keeps its type, and is read back as that type only.
    //
    // The type is always written out, as in set<std::string>("target", "door") or get_or<float>("speed", 0), and
    // never deduced from the value: "door" would otherwise be stored as a const char*, which get<std::string>
    // doesn't find, and 0 would look for an int where a float is stored.
    //
    // A pointer or reference from find or get stays valid, and sees the new value, when set gives its name a value
    // of the same type. Setting a value of another type, erase and clear destroy the value, and leave it dangling.
    class Blackboard
    {
    public:
        // Sets the value with the name, replacing any there was, of any type. One of the same type is assigned to
        // where it is, so pointers to it stay valid.
        template <typename T>
        void set(const std::string_view key, std::type_identity_t<T> value)
        {
            if (const auto found = m_values.find(key); found != m_values.end())
            {
                if (T* const existing = std::any_cast<T>(&found->second); existing != nullptr)
                {
                    *existing = std::move(value);
                }
                else
                {
                    found->second = std::move(value);
                }

                return;
            }

            m_values.emplace(std::string { key }, std::move(value));
        }

        // The value with the name, or null if there is none or it is of another type.
        template <typename T>
        [[nodiscard]] T* find(const std::string_view key)
        {
            const auto found = m_values.find(key);

            return found != m_values.end() ? std::any_cast<T>(&found->second) : nullptr;
        }

        template <typename T>
        [[nodiscard]] const T* find(const std::string_view key) const
        {
            const auto found = m_values.find(key);

            return found != m_values.end() ? std::any_cast<T>(&found->second) : nullptr;
        }

        // The value with the name. Throws if there is none or it is of another type.
        template <typename T>
        [[nodiscard]] T& get(const std::string_view key)
        {
            return checked(find<T>(key), key);
        }

        template <typename T>
        [[nodiscard]] const T& get(const std::string_view key) const
        {
            return checked(find<T>(key), key);
        }

        // The value with the name, or fallback if there is none or it is of another type.
        template <typename T>
        [[nodiscard]] T get_or(const std::string_view key, std::type_identity_t<T> fallback) const
        {
            const T* value = find<T>(key);

            return value != nullptr ? *value : std::move(fallback);
        }

        [[nodiscard]] bool contains(std::string_view key) const;

        void erase(std::string_view key);
        void clear();

    private:
        // Lets the values be looked up by a string_view without making a string first.
        struct key_hash
        {
            using is_transparent = void;

            [[nodiscard]] std::size_t operator()(std::string_view key) const;
        };

        template <typename T>
        [[nodiscard]] static T& checked(T* const value, const std::string_view key)
        {
            if (value == nullptr)
            {
                throw std::runtime_error(std::format("The blackboard has no '{}' of the type asked for", key));
            }

            return *value;
        }

        std::unordered_map<std::string, std::any, key_hash, std::equal_to<>> m_values;
    };
}
