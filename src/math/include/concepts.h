#pragma once

#include "int128.h"

#include <climits>
#include <cmath>
#include <concepts>
#include <type_traits>
#include <utility>

namespace math {

namespace detail {

/**
 * @brief Width in bits of an extended integer type, or 0 for other types.
 * @details Covers the types that std::integral may not know.
 */
template <class T> inline constexpr int extendedIntegerWidth = 0;

#ifdef CPPUTILS_INT128
/** @brief Width of int128_t. */
template <> inline constexpr int extendedIntegerWidth<int128_t> = 128;
#endif
#ifdef CPPUTILS_UINT128
/** @brief Width of uint128_t. */
template <> inline constexpr int extendedIntegerWidth<uint128_t> = 128;
#endif
#if defined(__clang__) && defined(__BITINT_MAXWIDTH__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbit-int-extension"
/** @brief Width of a signed _BitInt. */
template <int N> inline constexpr int extendedIntegerWidth<_BitInt(N)> = N;
/** @brief Width of an unsigned _BitInt. */
template <int N> inline constexpr int extendedIntegerWidth<unsigned _BitInt(N)> = N;
#pragma clang diagnostic pop
#endif

} // namespace detail

/**
 * @brief An integer type: a standard one, int128_t, uint128_t or a _BitInt. Never bool.
 * @details int128_t and uint128_t are those of int128.h. _BitInt is recognised with Clang, the only one of the
 * supported compilers that has it in C++. cv-qualified forms count.
 * @attention Unlike std::integral, bool is rejected, and the extended types are accepted whether or not the
 * compiler and standard library consider them integral.
 */
template <class T>
concept Integer = !std::same_as<std::remove_cv_t<T>, bool> &&
                  (std::integral<T> || detail::extendedIntegerWidth<std::remove_cv_t<T>> != 0);

/**
 * @brief Whether an Integer type is signed.
 * @details Use instead of std::is_signed_v, which is false for some of the extended types.
 */
template <Integer T> inline constexpr bool isSignedInteger = static_cast<T>(-1) < static_cast<T>(0);

namespace detail {

/**
 * @brief Computes the largest value of an Integer type without std::numeric_limits.
 * @return the largest value
 */
template <Integer T> consteval std::remove_cv_t<T> largestInteger() {
    using U = std::remove_cv_t<T>;
    if constexpr (!isSignedInteger<U>) {
        return static_cast<U>(~static_cast<U>(0));
    } else {
        constexpr int width = extendedIntegerWidth<U> != 0 ? extendedIntegerWidth<U> : sizeof(U) * CHAR_BIT;
        const U top = static_cast<U>(static_cast<U>(1) << (width - 2));
        return static_cast<U>(static_cast<U>(top - static_cast<U>(1)) + top);
    }
}

} // namespace detail

/**
 * @brief The largest value of an Integer type.
 * @details Use instead of std::numeric_limits, which is not specialised for some of the extended types.
 */
template <Integer T> inline constexpr std::remove_cv_t<T> maxInteger = detail::largestInteger<T>();

/** @brief v + v converts to T. */
template <class T>
concept HasPlus = requires(T v) {
    { v + v } -> std::convertible_to<T>;
};

/** @brief v - v converts to T. */
template <class T>
concept HasMinus = requires(T v) {
    { v - v } -> std::convertible_to<T>;
};

/** @brief v * v converts to T. */
template <class T>
concept HasMultiplies = requires(T v) {
    { v * v } -> std::convertible_to<T>;
};

/** @brief v / v converts to T. */
template <class T>
concept HasDivides = requires(T v) {
    { v / v } -> std::convertible_to<T>;
};

/** @brief v % v converts to T. */
template <class T>
concept HasModulus = requires(T v) {
    { v % v } -> std::convertible_to<T>;
};

/** @brief -v converts to T. */
template <class T>
concept HasNegation = requires(T v) {
    { -v } -> std::convertible_to<T>;
};

/** @brief std::sqrt(v) is valid and converts to T. */
template <class T>
concept HasStdSqrt = requires(T v) {
    { std::sqrt(v) } -> std::convertible_to<T>;
};

namespace detail {
/** @brief T converts to bool. */
template <class T>
concept BooleanTestableImpl = std::convertible_to<T, bool>;
} // namespace detail

/** @brief Both T and !v convert to bool. */
template <class T>
concept BooleanTestable = detail::BooleanTestableImpl<T> && requires(T&& v) {
    { !std::forward<T>(v) } -> detail::BooleanTestableImpl;
};

/** @brief v < v gives a BooleanTestable result. */
template <class T>
concept HasLess = requires(T v) {
    { v < v } -> BooleanTestable;
};

/** @brief v <= v gives a BooleanTestable result. */
template <class T>
concept HasLessEqual = requires(T v) {
    { v <= v } -> BooleanTestable;
};

/** @brief v > v gives a BooleanTestable result. */
template <class T>
concept HasGreater = requires(T v) {
    { v > v } -> BooleanTestable;
};

/** @brief v >= v gives a BooleanTestable result. */
template <class T>
concept HasGreaterEqual = requires(T v) {
    { v >= v } -> BooleanTestable;
};

/** @brief T has a callable member sum(). */
template <class T>
concept HasSum = requires(T v) {
    { v.sum() };
};

/** @brief v.dot(v) is valid. */
template <class T>
concept HasDotProduct = requires(T v) {
    { v.dot(v) };
};

/** @brief v.cross(v) is valid. */
template <class T>
concept HasCrossProduct = requires(T v) {
    { v.cross(v) };
};

/** @brief T has a callable member length(). */
template <class T>
concept HasLength = requires(T v) {
    { v.length() };
};

/** @brief T has a callable member lengthSquared(). */
template <class T>
concept HasLengthSquared = requires(T v) {
    { v.lengthSquared() };
};

/** @brief T has a callable member normalized(). */
template <class T>
concept HasNormalized = requires(T v) {
    { v.normalized() };
};

} // namespace math
