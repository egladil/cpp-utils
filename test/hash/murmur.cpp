#include <murmur.h>

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <forward_list>
#include <list>
#include <span>
#include <stdint.h>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

// The 32 bit values are those of the reference MurmurHash3_x86_32.
//
// The 64 bit variant has no published counterpart (the reference has only 32 and 128 bit versions).
// Its values were computed with a separate implementation and guard against changes in behaviour.

namespace {
constexpr std::string_view Alphabet = "abcdefghijklmnopq";

// Contains bytes with the high bit set, to catch sign extension
constexpr std::array<uint8_t, 9> HighBytes = {0x80, 0xff, 0x00, 0x7f, 0x81, 0xfe, 0x01, 0x90, 0xab};
constexpr uint32_t HighBytesHash32 = 0x214aab81;
constexpr uint64_t HighBytesHash64 = 0x4497588bb1a5a052;

template <typename T> constexpr T hashString(std::string_view text, T seed = 0) {
    return hash::murmurHash3<T>(text.begin(), text.end(), seed);
}

// The verification scheme of SMHasher: hash the keys {}, {0}, {0, 1}, ... with decreasing seeds, then hash the results
template <typename T> constexpr T verificationValue() {
    std::array<uint8_t, 256> key{};
    std::array<uint8_t, 256 * sizeof(T)> results{};

    for (size_t i = 0; i < key.size(); ++i) {
        key[i] = static_cast<uint8_t>(i);

        const T result = hash::murmurHash3<T>(key.begin(), key.begin() + i, static_cast<T>(256 - i));
        for (size_t j = 0; j < sizeof(T); ++j) {
            results[i * sizeof(T) + j] = static_cast<uint8_t>(result >> (j * 8));
        }
    }

    return hash::murmurHash3<T>(results.begin(), results.end());
}
} // namespace

TEST_CASE("32 bit MurmurHash3 reference values", "[murmurHash3]") {
    STATIC_REQUIRE(hash::murmurHash3(""sv) == 0);
    STATIC_REQUIRE(hash::murmurHash3(""sv, 1u) == 0x514e28b7);
    STATIC_REQUIRE(hash::murmurHash3(""sv, 0xffffffff) == 0x81f16f39);
    STATIC_REQUIRE(hash::murmurHash3("test"sv) == 0xba6bd213);
    STATIC_REQUIRE(hash::murmurHash3("hello"sv) == 0x248bfa47);
    STATIC_REQUIRE(hash::murmurHash3("hello"sv, 42) == 0xe2dbd2e1);
    STATIC_REQUIRE(hash::murmurHash3("hello"sv, 0xdeadbeef) == 0xb7748c4e);
    STATIC_REQUIRE(hash::murmurHash3("foobar"sv) == 0xa4c4d4bd);
    STATIC_REQUIRE(hash::murmurHash3("the quick brown fox"sv) == 0x1efc4bf4);
    STATIC_REQUIRE(hash::murmurHash3("Hello, world!"sv) == 0xc0363e43);
    STATIC_REQUIRE(hash::murmurHash3("Hello, world!"sv, 0x9747b28c) == 0x24884cba);
    STATIC_REQUIRE(hash::murmurHash3("The quick brown fox jumps over the lazy dog"sv, 0x9747b28c) == 0x2fa826cd);
    STATIC_REQUIRE(hash::murmurHash3("\xff\xff\xff\xff"sv) == 0x76293b50);
    STATIC_REQUIRE(hash::murmurHash3("\x21\x43\x65\x87"sv) == 0xf55b516b);
}

TEST_CASE("64 bit MurmurHash3 values", "[murmurHash3]") {
    STATIC_REQUIRE(hashString<uint64_t>("") == 0);
    STATIC_REQUIRE(hashString<uint64_t>("", 1) == 0xb456bcfc34c2cb2c);
    STATIC_REQUIRE(hashString<uint64_t>("Hello, world!") == 0xefd54264b15b1d47);
    STATIC_REQUIRE(hashString<uint64_t>("Hello, world!", 0x9747b28c) == 0x5fc32f827e69cde4);
    STATIC_REQUIRE(hashString<uint64_t>("the quick brown fox") == 0x05653a134d313f4b);
    // A seed using the upper 32 bits
    STATIC_REQUIRE(hashString<uint64_t>("the quick brown fox", 0x1234567890abcdef) == 0x3bbaa38ee2ffa428);
}

TEST_CASE("64 bit MurmurHash3 of empty input is the final mix of the seed", "[murmurHash3]") {
    STATIC_REQUIRE(hashString<uint64_t>("") == hash::detail::fmix<uint64_t>(0));
    STATIC_REQUIRE(hashString<uint64_t>("", 1) == hash::detail::fmix<uint64_t>(1));
}

TEST_CASE("MurmurHash3 of every block and tail length", "[murmurHash3]") {
    constexpr std::array<uint32_t, Alphabet.size() + 1> Expected32 = {
        0x00000000, 0x3c2569b2, 0x9bbfd75f, 0xb3dd93fa, 0x43ed676a, 0xe89b9af6, 0x6181c085, 0x883c9b06, 0x49ddccc4,
        0x421406f0, 0x88927791, 0x5f3b25df, 0xa36f3d27, 0xf212161b, 0xf8526df0, 0x9d09f7d2, 0xe76291ed, 0xb6655e4a};
    constexpr std::array<uint64_t, Alphabet.size() + 1> Expected64 = {
        0x0000000000000000, 0x1d3547705c43c07e, 0x78ba0279be96555c, 0x37cf0eb5f11c0ee3, 0x493a5615a52a93ad,
        0xf26879fea0dd515e, 0x85a8610dbea8a814, 0xa4b0b3728d2297a0, 0x43780ace7058cc1b, 0xce6764a1db9602c8,
        0x0af3a93c4f47a718, 0x6bdf258c2a811cc5, 0xb0ae475ae4b8baee, 0x000c2885cdfb0029, 0xbf6341cac6cd285a,
        0x9370b41a58f30535, 0x8f9bf8844f3d14af, 0x512134c641393cb3};

    for (size_t length = 0; length <= Alphabet.size(); ++length) {
        CAPTURE(length);
        const std::string_view text = Alphabet.substr(0, length);

        REQUIRE(hash::murmurHash3(text) == Expected32[length]);
        REQUIRE(hashString<uint64_t>(text) == Expected64[length]);

        const auto bytes = std::as_bytes(std::span(text));
        REQUIRE(hash::murmurHash3<uint32_t>(bytes) == Expected32[length]);
        REQUIRE(hash::murmurHash3<uint64_t>(bytes) == Expected64[length]);
    }
}

TEST_CASE("MurmurHash3 verification value", "[murmurHash3]") {
    STATIC_REQUIRE(verificationValue<uint32_t>() == 0xb0f57ee3);
    STATIC_REQUIRE(verificationValue<uint64_t>() == 0x9599ca91eccb09de);
}

TEST_CASE("MurmurHash3 span overloads agree on bytes with the high bit set", "[murmurHash3]") {
    const auto bytes = std::as_bytes(std::span(HighBytes));
    const std::span<const uint8_t> unsignedBytes(HighBytes);
    const std::span<const int8_t> signedBytes(reinterpret_cast<const int8_t*>(HighBytes.data()), HighBytes.size());

    REQUIRE(hash::murmurHash3<uint32_t>(unsignedBytes) == HighBytesHash32);
    REQUIRE(hash::murmurHash3<uint32_t>(bytes) == HighBytesHash32);
    REQUIRE(hash::murmurHash3<uint32_t>(signedBytes) == HighBytesHash32);

    REQUIRE(hash::murmurHash3<uint64_t>(unsignedBytes) == HighBytesHash64);
    REQUIRE(hash::murmurHash3<uint64_t>(bytes) == HighBytesHash64);
    REQUIRE(hash::murmurHash3<uint64_t>(signedBytes) == HighBytesHash64);
}

TEST_CASE("MurmurHash3 span overloads use the seed", "[murmurHash3]") {
    constexpr std::string_view Text = "Hello, world!";
    const std::span<const uint8_t> unsignedBytes(reinterpret_cast<const uint8_t*>(Text.data()), Text.size());
    const std::span<const int8_t> signedBytes(reinterpret_cast<const int8_t*>(Text.data()), Text.size());
    const auto bytes = std::as_bytes(unsignedBytes);
    // The span overloads only accept a seed of exactly the hash type
    constexpr uint64_t Seed64 = 0x9747b28c;

    REQUIRE(hash::murmurHash3<uint32_t>(unsignedBytes, 0x9747b28c) == 0x24884cba);
    REQUIRE(hash::murmurHash3<uint32_t>(signedBytes, 0x9747b28c) == 0x24884cba);
    REQUIRE(hash::murmurHash3<uint32_t>(bytes, 0x9747b28c) == 0x24884cba);

    REQUIRE(hash::murmurHash3<uint64_t>(unsignedBytes, Seed64) == 0x5fc32f827e69cde4);
    REQUIRE(hash::murmurHash3<uint64_t>(signedBytes, Seed64) == 0x5fc32f827e69cde4);
    REQUIRE(hash::murmurHash3<uint64_t>(bytes, Seed64) == 0x5fc32f827e69cde4);
}

TEST_CASE("MurmurHash3 over non random access iterators", "[murmurHash3]") {
    const std::list<char> list(Alphabet.begin(), Alphabet.end());
    const std::forward_list<char> forwardList(Alphabet.begin(), Alphabet.end());

    REQUIRE(hash::murmurHash3<uint32_t>(list.begin(), list.end()) == hash::murmurHash3(Alphabet));
    REQUIRE(hash::murmurHash3<uint32_t>(forwardList.begin(), forwardList.end()) == hash::murmurHash3(Alphabet));
    REQUIRE(hash::murmurHash3<uint64_t>(list.begin(), list.end()) == hashString<uint64_t>(Alphabet));
    REQUIRE(hash::murmurHash3<uint64_t>(forwardList.begin(), forwardList.end()) == hashString<uint64_t>(Alphabet));
}
