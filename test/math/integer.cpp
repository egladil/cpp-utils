#include "integer.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>

using math::ipow;

TEST_CASE("ipow raises to a power", "[integer]") {
    CHECK(ipow(3, 0) == 1);
    CHECK(ipow(0, 0) == 1);
    CHECK(ipow(0, 5) == 0);
    CHECK(ipow(3, 1) == 3);
    CHECK(ipow(3, 4) == 81);
    CHECK(ipow(-3, 3) == -27);
    CHECK(ipow(-3, 4) == 81);
    CHECK(ipow(7u, 3u) == 343u);
}

TEST_CASE("ipow with a negative exponent truncates toward zero", "[integer]") {
    CHECK(ipow(1, -5) == 1);
    CHECK(ipow(-1, -3) == -1);
    CHECK(ipow(-1, -4) == 1);
    CHECK(ipow(2, -1) == 0);
    CHECK(ipow(-5, -2) == 0);
}

TEST_CASE("ipow reaches the limits of the type without overflow", "[integer]") {
    CHECK(ipow<std::int8_t>(2, 6) == 64);
    CHECK(ipow<std::int8_t>(-2, 7) == -128);
    CHECK(ipow<std::int32_t>(-2, 31) == std::numeric_limits<std::int32_t>::min());
    CHECK(ipow<std::uint64_t>(2, 63) == std::uint64_t{1} << 63);
    CHECK(ipow<std::int64_t>(3, 39) == 4052555153018976267LL);
    // Iterative, so a large exponent does not exhaust the stack.
    CHECK(ipow(1, 100'000'000) == 1);
}

TEST_CASE("ipow works in constant expressions", "[integer]") {
    STATIC_REQUIRE(ipow(2, 10) == 1024);
    STATIC_REQUIRE(ipow(2, -1) == 0);
    STATIC_REQUIRE(ipow<std::int8_t>(-2, 7) == -128);
}
