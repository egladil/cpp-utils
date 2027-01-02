#include "distance.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <limits>
#include <utility>

using Catch::Approx;

namespace {

/** @brief A point that structured bindings split into two numbers. */
struct Point {
    /** @brief Horizontal coordinate. */
    std::int16_t x;
    /** @brief Vertical coordinate. */
    std::int16_t y;
};

} // namespace

TEST_CASE("distanceXySquared is x*x + y*y", "[distance]") {
    CHECK(math::distanceXySquared(Point{0, 0}, Point{3, 4}) == 25);
    CHECK(math::distanceXySquared(Point{3, 4}, Point{0, 0}) == 25);
    CHECK(math::distanceXySquared(Point{0, 0}, Point{-3, 4}) == 25);
    CHECK(math::distanceXySquared(Point{5, 5}, Point{8, 5}) == 9);
    CHECK(math::distanceXySquared(Point{-32768, 0}, Point{32767, 0}) == 65535.0 * 65535.0);
}

TEST_CASE("Distances of pairs, arrays and structs", "[distance]") {
    CHECK(math::distanceXy(std::pair{1.5, 2.0}, std::array{4.5, 6.0}) == Approx(5));
    CHECK(math::distanceXy(Point{1, 1}, std::pair{1, 1}) == 0);
    CHECK(math::invDistanceXySquared(Point{0, 0}, Point{3, 4}) == Approx(1.0 / 25));
    CHECK(math::invDistanceXy(Point{0, 0}, Point{3, 4}) == Approx(0.2));
    CHECK(math::invDistanceXy(Point{1, 1}, Point{1, 1}) == std::numeric_limits<double>::infinity());
    CHECK(math::invDistanceXySquared(Point{1, 1}, Point{1, 1}) == std::numeric_limits<double>::infinity());
}

TEST_CASE("Distances work in constant expressions", "[distance]") {
    STATIC_REQUIRE(math::distanceXySquared(Point{0, 0}, Point{3, 4}) == 25);
    STATIC_REQUIRE(math::distanceXy(Point{0, 0}, Point{3, 4}) == 5);
    STATIC_REQUIRE(math::invDistanceXySquared(Point{0, 0}, Point{0, 2}) == 0.25);
    STATIC_REQUIRE(math::invDistanceXy(Point{0, 0}, Point{0, 2}) == 0.5);
}
