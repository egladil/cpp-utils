#include "enum_limits.h"
#include "enum_iterator.h"
#include "enum_set.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using enums::EnumLimits;

namespace {

/** @brief Consecutive enumerators from 0. */
enum class Plain {
    /** @brief Value 0. */
    A,
    /** @brief Value 1. */
    B,
    /** @brief Value 2. */
    C
};

/** @brief A gap between the enumerators. */
enum class Gaps {
    /** @brief Value 2. */
    Low = 2,
    /** @brief Value 9. */
    High = 9
};

/** @brief Only negative enumerators. */
enum class Negative : int {
    /** @brief Value -7. */
    Lowest = -7,
    /** @brief Value -2. */
    Highest = -2
};

/** @brief A Count enumerator without a specialisation. */
enum class WithCount {
    /** @brief Value 0. */
    A,
    /** @brief Value 1. */
    B,
    /** @brief Value 2. */
    Count
};

/** @brief No enumerators. */
enum class None {};

/** @brief One enumerator lies outside the magic_enum range. */
enum class OutOfRange : int {
    /** @brief Within the range. */
    Seen = 3,
    /** @brief Outside the range. */
    Hidden = 1000
};

/** @brief Needs a widened magic_enum range. */
enum class Large : int {
    /** @brief Value 0. */
    Small = 0,
    /** @brief Value 300, beyond the default range. */
    Big = 300
};

} // namespace

/** @brief Widens the magic_enum range to cover Large. */
template <> struct magic_enum::customize::enum_range<Large> {
    /** @brief Lowest value searched. */
    static constexpr int min = 0;
    /** @brief Highest value searched. */
    static constexpr int max = 300;
};

TEST_CASE("Default EnumLimits span the enumerators magic_enum finds", "[enum]") {
    STATIC_REQUIRE(EnumLimits<Plain>::first == 0);
    STATIC_REQUIRE(EnumLimits<Plain>::end == 3);
    STATIC_REQUIRE(EnumLimits<Gaps>::first == 2);
    STATIC_REQUIRE(EnumLimits<Gaps>::end == 10);
    STATIC_REQUIRE(EnumLimits<Negative>::first == -7);
    STATIC_REQUIRE(EnumLimits<Negative>::end == -1);
    STATIC_REQUIRE(EnumLimits<WithCount>::end == 3);
}

TEST_CASE("An enum without enumerators has an empty range", "[enum]") {
    STATIC_REQUIRE(EnumLimits<None>::first == 0);
    STATIC_REQUIRE(EnumLimits<None>::end == 0);
    CHECK(enums::IterateEnum<None>().empty());
    CHECK(enums::EnumSet<None>().empty());
}

TEST_CASE("Enumerators outside the magic_enum range are ignored unless the range is widened", "[enum]") {
    STATIC_REQUIRE(EnumLimits<OutOfRange>::first == 3);
    STATIC_REQUIRE(EnumLimits<OutOfRange>::end == 4);
    STATIC_REQUIRE(EnumLimits<Large>::first == 0);
    STATIC_REQUIRE(EnumLimits<Large>::end == 301);
}
