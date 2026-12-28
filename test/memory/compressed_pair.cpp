#include "compressed_pair.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Members", "[CompressedPair]") {
    const memory::CompressedPair<int, int> pair(1, 2);

    REQUIRE(pair.first() == 1);
    REQUIRE(pair.second() == 2);
}

TEST_CASE("Assignment operators return the pair", "[CompressedPair]") {
    memory::CompressedPair<int, int> source(1, 2);
    memory::CompressedPair<int, int> destination(3, 4);

    SECTION("copy") {
        auto& result = destination.operator= <void>(source);
        REQUIRE(&result == &destination);
    }

    SECTION("move") {
        auto& result = destination.operator= <void>(std::move(source));
        REQUIRE(&result == &destination);
    }

    REQUIRE(destination.first() == 1);
    REQUIRE(destination.second() == 2);
}
