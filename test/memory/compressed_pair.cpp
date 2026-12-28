#include "compressed_pair.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Members", "[CompressedPair]") {
    const memory::CompressedPair<int, int> pair(1, 2);

    REQUIRE(pair.first() == 1);
    REQUIRE(pair.second() == 2);
}
