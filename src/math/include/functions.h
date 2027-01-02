#pragma once

#include "concepts.h"

#include <cmath>
#include <concepts>
#include <limits>
#include <type_traits>

namespace math {

/**
 * @brief Square root that also works in constant expressions.
 * @details At run time uses std::sqrt where it exists for T, otherwise Newton's method. At compile time always uses
 * Newton's method, which may differ from std::sqrt by one unit in the last place. Negative floating point values
 * give quiet NaN, NaN gives NaN, positive infinity gives infinity and zero keeps its sign, in both modes. Integer
 * types, as the Integer concept defines them, give the square root rounded down, computed without floating point.
 * @param value The value
 * @return the square root, or -1 for a negative signed integer
 * @attention A negative signed integer gives -1 to indicate an error, not NaN or 0.
 */
template <typename T>
    requires HasPlus<T> && HasMultiplies<T> && HasDivides<T>
constexpr T sqrt(T value);

/** @brief math::sqrt(v) is valid and converts to T. */
template <class T>
concept HasMathSqrt = requires(T v) {
    { math::sqrt(v) } -> std::convertible_to<T>;
};

namespace detail {

/**
 * @brief Integer square root rounded down, by Newton's method.
 * @details Starts from the smallest power of two above the root, so that few Newton steps follow even for wide types.
 * @param value The value
 * @return the root, or -1 for a negative signed value
 */
template <Integer T> constexpr T integerSqrt(T value) {
    if constexpr (isSignedInteger<T>) {
        if (value < static_cast<T>(0)) {
            return static_cast<T>(-1);
        }
    }
    if (value == static_cast<T>(0) || value == static_cast<T>(1)) {
        return value;
    }
    const T two = static_cast<T>(2);
    T root = two;
    for (T rest = value; rest > static_cast<T>(3); rest = static_cast<T>(rest >> 2)) {
        root = static_cast<T>(root << 1);
    }
    T next = static_cast<T>((root + value / root) / two);
    while (next < root) {
        root = next;
        next = static_cast<T>((root + value / root) / two);
    }
    return root;
}

/**
 * @brief Square root by Newton's method, usable in constant expressions.
 * @details NaN, zero and positive infinity are returned unchanged. Scaling by powers of four into [1, 4) is exact and
 * keeps the number of Newton steps small for any magnitude.
 * @param value The value
 * @return the root; quiet NaN for a negative value
 */
template <typename T> constexpr T newtonSqrt(T value) {
    if (value != value || value == static_cast<T>(0)) {
        return value;
    }
    if (value < static_cast<T>(0)) {
        return std::numeric_limits<T>::quiet_NaN();
    }
    if (std::numeric_limits<T>::has_infinity && value == std::numeric_limits<T>::infinity()) {
        return value;
    }

    T scale = static_cast<T>(1);
    while (value >= static_cast<T>(4)) {
        value = value / static_cast<T>(4);
        scale = scale * static_cast<T>(2);
    }
    while (value < static_cast<T>(1)) {
        value = value * static_cast<T>(4);
        scale = scale / static_cast<T>(2);
    }

    T root = (value + static_cast<T>(1)) / static_cast<T>(2);
    T next = (root + value / root) / static_cast<T>(2);
    while (next < root) {
        root = next;
        next = (root + value / root) / static_cast<T>(2);
    }
    return root * scale;
}

} // namespace detail

template <typename T>
    requires HasPlus<T> && HasMultiplies<T> && HasDivides<T>
constexpr T sqrt(T value) {
    if constexpr (Integer<T>) {
        return detail::integerSqrt(value);
    } else {
#if defined(__cpp_if_consteval)
        if consteval {
            return detail::newtonSqrt(value);
        }
#else
        if (std::is_constant_evaluated()) {
            return detail::newtonSqrt(value);
        }
#endif
        if constexpr (HasStdSqrt<T>) {
            return std::sqrt(value);
        } else {
            return detail::newtonSqrt(value);
        }
    }
}

} // namespace math
