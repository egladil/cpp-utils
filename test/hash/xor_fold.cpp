#include "xor_fold.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>

using hash::xorFold;

TEST_CASE("xorFold XORs the pieces of a value together", "[hash]") {
    CHECK(xorFold<std::uint8_t>(std::uint32_t{0x01020408}) == 0x0f);
    CHECK(xorFold<std::uint16_t>(std::uint32_t{0x12345678}) == (0x1234 ^ 0x5678));
    CHECK(xorFold<std::uint32_t>(std::uint64_t{0x0123456789abcdef}) == (0x01234567u ^ 0x89abcdefu));
    CHECK(xorFold<std::uint32_t>(std::uint32_t{0xdeadbeef}) == 0xdeadbeefu);
    CHECK(xorFold<std::uint8_t>(std::uint64_t{0}) == 0);
}

TEST_CASE("xorFold treats signed values as bit patterns", "[hash]") {
    CHECK(xorFold<std::int32_t>(std::int64_t{-1}) == 0);
    CHECK(xorFold<std::uint8_t>(std::int16_t{-1}) == 0);
    CHECK(xorFold<std::int32_t>(std::numeric_limits<std::int64_t>::min()) == std::numeric_limits<std::int32_t>::min());
    CHECK(xorFold<std::int8_t>(std::int16_t{0x7f80}) == -1);
    CHECK(xorFold<std::int32_t>(std::int32_t{-5}) == -5);
}

TEST_CASE("xorFold works in constant expressions", "[hash]") {
    STATIC_REQUIRE(xorFold<std::uint8_t>(std::uint16_t{0xff0f}) == 0xf0);
}
