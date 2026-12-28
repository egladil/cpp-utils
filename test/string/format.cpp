#include "format_util.h"
#include "null_terminated_string.h"
#include <catch2/catch_test_macros.hpp>

#include <string>

TEST_CASE("Short output", "[formatPrintF]") {
    const auto buffer = str::formatPrintF("%s %d", "test", 1234);

    REQUIRE(std::string_view(buffer.data(), buffer.size()) == "test 1234");
}

TEST_CASE("Output larger than the inline buffer", "[formatPrintF]") {
    const std::string argument(1000, 'a');
    const auto buffer = str::formatPrintF("%s %d", argument.c_str(), 1234);

    REQUIRE(std::string_view(buffer.data(), buffer.size()) == argument + " 1234");
}

TEST_CASE("Copy when needed", "[NullTerminatedString]") {
    const std::string source("test1234");

    SECTION("already terminated") {
        const str::NullTerminatedString string{std::string_view(source)};
        REQUIRE(string.c_str() == source.c_str());
    }

    SECTION("not terminated") {
        const str::NullTerminatedString string{std::string_view(source).substr(0, 4)};
        REQUIRE(string.c_str() != source.c_str());
        REQUIRE(std::string_view(string.c_str()) == "test");
    }
}
