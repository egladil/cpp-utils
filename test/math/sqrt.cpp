#include "functions.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

namespace {

/**
 * @brief Checks that two numbers are equal or neighbouring.
 * @param actual The result
 * @param expected The reference
 * @return true if they differ by at most one unit in the last place
 */
template <typename T> bool withinOneUlp(T actual, T expected) {
    return actual == expected || std::nextafter(expected, actual) == actual;
}

} // namespace

TEST_CASE("sqrt at run time matches std::sqrt", "[sqrt]") {
    for (double value : {0.0, 1.0, 2.0, 5.0, 100.0, 1e300, 1e-300, std::numeric_limits<double>::denorm_min()}) {
        CHECK(math::sqrt(value) == std::sqrt(value));
    }
    CHECK(math::sqrt(2.0f) == std::sqrt(2.0f));
    CHECK(std::isnan(math::sqrt(-1.0)));
    CHECK(std::isnan(math::sqrt(std::numeric_limits<double>::quiet_NaN())));
    CHECK(math::sqrt(std::numeric_limits<double>::infinity()) == std::numeric_limits<double>::infinity());
    CHECK(std::signbit(math::sqrt(-0.0)));
    CHECK(math::sqrt(17) == 4);
    CHECK(math::sqrt(std::uint64_t{1} << 62) == std::uint64_t{1} << 31);
    CHECK(math::sqrt(-4) == -1);
    CHECK(math::sqrt(std::numeric_limits<int>::min()) == -1);
    CHECK(math::sqrt(std::int8_t{127}) == 11);
    CHECK(math::sqrt(std::int8_t{-1}) == -1);
    CHECK(math::sqrt(std::numeric_limits<std::int8_t>::min()) == -1);
}

// Runs in C++20 through std::is_constant_evaluated and in C++23 through if consteval.
TEST_CASE("sqrt in constant expressions", "[sqrt]") {
    STATIC_REQUIRE(math::sqrt(0.0) == 0.0);
    STATIC_REQUIRE(math::sqrt(4.0) == 2.0);
    STATIC_REQUIRE(math::sqrt(144.0f) == 12.0f);

    constexpr double two = math::sqrt(2.0);
    constexpr float five = math::sqrt(5.0f);
    constexpr double huge = math::sqrt(1e300);
    constexpr double tiny = math::sqrt(1e-300);
    constexpr double largest = math::sqrt(std::numeric_limits<double>::max());
    constexpr double smallest = math::sqrt(std::numeric_limits<double>::denorm_min());
    CHECK(withinOneUlp(two, std::sqrt(2.0)));
    CHECK(withinOneUlp(five, std::sqrt(5.0f)));
    CHECK(withinOneUlp(huge, std::sqrt(1e300)));
    CHECK(withinOneUlp(tiny, std::sqrt(1e-300)));
    CHECK(withinOneUlp(largest, std::sqrt(std::numeric_limits<double>::max())));
    CHECK(withinOneUlp(smallest, std::sqrt(std::numeric_limits<double>::denorm_min())));

    constexpr double negative = math::sqrt(-1.0);
    constexpr double nan = math::sqrt(std::numeric_limits<double>::quiet_NaN());
    constexpr double infinity = math::sqrt(std::numeric_limits<double>::infinity());
    constexpr double negativeZero = math::sqrt(-0.0);
    CHECK(std::isnan(negative));
    CHECK(std::isnan(nan));
    CHECK(infinity == std::numeric_limits<double>::infinity());
    CHECK(std::signbit(negativeZero));

    STATIC_REQUIRE(math::sqrt(0) == 0);
    STATIC_REQUIRE(math::sqrt(17) == 4);
    STATIC_REQUIRE(math::sqrt(std::uint64_t{1} << 62) == std::uint64_t{1} << 31);
    STATIC_REQUIRE(math::sqrt(std::numeric_limits<std::uint32_t>::max()) == 65535u);
    STATIC_REQUIRE(math::sqrt(-4) == -1);
    STATIC_REQUIRE(math::sqrt(std::numeric_limits<int>::min()) == -1);
    STATIC_REQUIRE(math::sqrt(std::int8_t{127}) == 11);
    STATIC_REQUIRE(math::sqrt(std::int8_t{-1}) == -1);
    STATIC_REQUIRE(math::sqrt(std::numeric_limits<std::int8_t>::min()) == -1);
}

static_assert(math::HasMathSqrt<double>);
static_assert(math::HasMathSqrt<int>);
static_assert(!math::HasMathSqrt<int*>);
