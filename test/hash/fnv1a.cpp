#include <fnv1a.h>

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <list>
#include <span>
#include <stdint.h>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

namespace {
// Contains bytes with the high bit set, to catch sign extension
constexpr std::array<uint8_t, 9> HighBytes = {0x80, 0xff, 0x00, 0x7f, 0x81, 0xfe, 0x01, 0x90, 0xab};
constexpr uint32_t HighBytesHash32 = 0xd5a289f4;
constexpr uint64_t HighBytesHash64 = 0x2818b21c4a592d54;
} // namespace

TEST_CASE("32 bit FNV-1a reference values", "[fnv1a]") {
    STATIC_REQUIRE(hash::fnv1a<uint32_t>(""sv) == 0x811c9dc5);
    STATIC_REQUIRE(hash::fnv1a<uint32_t>("a"sv) == 0xe40c292c);
    STATIC_REQUIRE(hash::fnv1a<uint32_t>("b"sv) == 0xe70c2de5);
    STATIC_REQUIRE(hash::fnv1a<uint32_t>("foobar"sv) == 0xbf9cf968);
    STATIC_REQUIRE(hash::fnv1a<uint32_t>("Hello, world!"sv) == 0xed90f094);
    STATIC_REQUIRE(hash::fnv1a<uint32_t>("hello world"sv) == 0xd58b3fa7);
}

TEST_CASE("64 bit FNV-1a reference values", "[fnv1a]") {
    STATIC_REQUIRE(hash::fnv1a<uint64_t>(""sv) == 0xcbf29ce484222325);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>("a"sv) == 0xaf63dc4c8601ec8c);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>("b"sv) == 0xaf63df4c8601f1a5);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>("foobar"sv) == 0x85944171f73967e8);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>("Hello, world!"sv) == 0x38d1334144987bf4);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>("hello world"sv) == 0x779a65e7023cd2e7);
}

TEST_CASE("FNV-1a of empty input is the offset basis", "[fnv1a]") {
    STATIC_REQUIRE(hash::fnv1a<uint32_t>(""sv) == hash::detail::Fnv1Constants<uint32_t>::Offset);
    STATIC_REQUIRE(hash::fnv1a<uint64_t>(""sv) == hash::detail::Fnv1Constants<uint64_t>::Offset);
}

TEST_CASE("FNV-1a includes null bytes", "[fnv1a]") {
    REQUIRE(hash::fnv1a<uint32_t>("\0"sv) == 0x050c5d1f);
    REQUIRE(hash::fnv1a<uint64_t>("\0"sv) == 0xaf63bd4c8601b7df);
}

TEST_CASE("FNV-1a of a string literal stops at the terminator", "[fnv1a]") {
    REQUIRE(hash::fnv1a<uint32_t>("foobar") == 0xbf9cf968);
    REQUIRE(hash::fnv1a<uint32_t>(std::string("foobar")) == 0xbf9cf968);
}

TEST_CASE("FNV-1a span overloads agree on bytes with the high bit set", "[fnv1a]") {
    const auto bytes = std::as_bytes(std::span(HighBytes));
    const std::span<const int8_t> signedBytes(reinterpret_cast<const int8_t*>(HighBytes.data()), HighBytes.size());
    const std::string_view text(reinterpret_cast<const char*>(HighBytes.data()), HighBytes.size());

    REQUIRE(hash::fnv1a<uint32_t>(std::span<const uint8_t>(HighBytes)) == HighBytesHash32);
    REQUIRE(hash::fnv1a<uint32_t>(bytes) == HighBytesHash32);
    REQUIRE(hash::fnv1a<uint32_t>(signedBytes) == HighBytesHash32);
    REQUIRE(hash::fnv1a<uint32_t>(text) == HighBytesHash32);

    REQUIRE(hash::fnv1a<uint64_t>(std::span<const uint8_t>(HighBytes)) == HighBytesHash64);
    REQUIRE(hash::fnv1a<uint64_t>(bytes) == HighBytesHash64);
    REQUIRE(hash::fnv1a<uint64_t>(signedBytes) == HighBytesHash64);
    REQUIRE(hash::fnv1a<uint64_t>(text) == HighBytesHash64);
}

TEST_CASE("FNV-1a over iterators", "[fnv1a]") {
    const std::list<char> list = {'f', 'o', 'o', 'b', 'a', 'r'};

    REQUIRE(hash::fnv1a<uint32_t>(list.begin(), list.end()) == 0xbf9cf968);
    REQUIRE(hash::fnv1a<uint64_t>(list.begin(), list.end()) == 0x85944171f73967e8);
}
