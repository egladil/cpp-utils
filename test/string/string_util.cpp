#include "string_util.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Snake case", "[string_util]") {
    constexpr str::InlineString<32> string("someValue other-Value");

    REQUIRE(str::toLowerSnakeCase(string) == std::string_view("some_value_other_value"));
    REQUIRE(str::toUpperSnakeCase(string) == std::string_view("SOME_VALUE_OTHER_VALUE"));
}
