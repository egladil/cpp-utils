#pragma once

#include "enum_limits.h"

#include <concepts>
#include <cstdint>

/** @brief Four consecutive values. */
enum class Color : int {
    /** @brief Value 0. */
    Red,
    /** @brief Value 1. */
    Green,
    /** @brief Value 2. */
    Blue,
    /** @brief Value 3. */
    Yellow
};

/** @brief Negative values and gaps. */
enum class Signed : std::int8_t {
    /** @brief Value -3. */
    Minus = -3,
    /** @brief Value 0. */
    Zero = 0,
    /** @brief Value 2. */
    Two = 2
};

/** @brief Wide gaps, spanning more than two 64-bit words. */
enum class Sparse : int {
    /** @brief Value 1. */
    A = 1,
    /** @brief Value 5. */
    B = 5,
    /** @brief Value 70. */
    C = 70,
    /** @brief Value 130. */
    D = 130
};

/** @brief No enumerators; the limits below give 200 values. */
enum class Wide : std::uint8_t {};

/** @brief No enumerators; every value of the unsigned underlying type is within the limits. */
enum class Full : std::uint8_t {};

/** @brief No enumerators; every value of the signed underlying type is within the limits. */
enum class FullSigned : std::int8_t {};

/** @brief An enum with an empty range. */
enum class Empty : int {};

/** @brief Ends with a Count enumerator. */
enum class Counted {
    /** @brief Value 0. */
    X,
    /** @brief Value 1. */
    Y,
    /** @brief Value 2, the end of the range. */
    Count
};

/** @brief T has an enumerator named Count. */
template <typename T>
concept HasCountEnumerator = requires {
    { T::Count } -> std::convertible_to<T>;
};

/** @brief Specialises EnumLimits for one enum with the range [First, End). */
#define TEST_ENUM_LIMITS(Enum, First, End)                                                                             \
    template <> struct enums::EnumLimits<Enum> {                                                                       \
        static constexpr std::intmax_t first = First;                                                                  \
        static constexpr std::intmax_t end = End;                                                                      \
    }

TEST_ENUM_LIMITS(Color, 0, 4);
TEST_ENUM_LIMITS(Signed, -3, 3);
TEST_ENUM_LIMITS(Sparse, 1, 131);
TEST_ENUM_LIMITS(Wide, 0, 200);
TEST_ENUM_LIMITS(Full, 0, 256);
TEST_ENUM_LIMITS(FullSigned, -128, 128);
TEST_ENUM_LIMITS(Empty, 0, 0);

/** @brief Ends the range of every enum with a Count enumerator just before it. */
template <typename T>
    requires HasCountEnumerator<T>
struct enums::EnumLimits<T> {
    /** @brief Lowest value. */
    static constexpr std::intmax_t first = 0;
    /** @brief The Count enumerator. */
    static constexpr std::intmax_t end = static_cast<std::intmax_t>(T::Count);
};
