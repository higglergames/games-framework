#pragma once

#include "core/rgb.hpp"

// Values with +, - and * by a float, such as float, core::vec2 and math::vec3, that give the same type back. Whole
// numbers don't: an int times a float is a float, and storing it in an int again would cut off its fraction.
template <typename T>
concept HasBlendOperators = requires(const T a, const T b, const float amount)
{
    { a + b }      -> std::same_as<T>;
    { a - b }      -> std::same_as<T>;
    { a * amount } -> std::same_as<T>;
};

// How Tween and Timeline add, subtract and scale values to blend them. Types with the operators work as they are;
// others get a specialization with the same 3 functions, as core::rgb does below.
template <typename T>
class Interpolation;

template <typename T>
    requires HasBlendOperators<T>
class Interpolation<T>
{
public:
    [[nodiscard]] static T add(const T& a, const T& b)
    {
        return a + b;
    }

    [[nodiscard]] static T subtract(const T& a, const T& b)
    {
        return a - b;
    }

    [[nodiscard]] static T scale(const T& value, const float amount)
    {
        return value * amount;
    }

    Interpolation() = delete;
};

template <>
class Interpolation<core::rgb>
{
public:
    [[nodiscard]] static core::rgb add(const core::rgb& a, const core::rgb& b)
    {
        return { a.r + b.r, a.g + b.g, a.b + b.b };
    }

    [[nodiscard]] static core::rgb subtract(const core::rgb& a, const core::rgb& b)
    {
        return { a.r - b.r, a.g - b.g, a.b - b.b };
    }

    [[nodiscard]] static core::rgb scale(const core::rgb& value, const float amount)
    {
        return { value.r * amount, value.g * amount, value.b * amount };
    }

    Interpolation() = delete;
};

// Values Tween and Timeline can blend: ones Interpolation can add, subtract and scale.
template <typename T>
concept Interpolable = requires(const T a, const T b, const float amount)
{
    { Interpolation<T>::add(a, b) }        -> std::same_as<T>;
    { Interpolation<T>::subtract(a, b) }   -> std::same_as<T>;
    { Interpolation<T>::scale(a, amount) } -> std::same_as<T>;
};

// Blends values with their Interpolation.
class Blend
{
public:
    // The value part of the way from one value to another: from at 0 and to at 1. amount can go past them, for
    // eases that overshoot.
    template <Interpolable T>
    [[nodiscard]] static T between(const T& from, const T& to, const float amount)
    {
        return Interpolation<T>::add(from, Interpolation<T>::scale(Interpolation<T>::subtract(to, from), amount));
    }

    Blend() = delete;
};
