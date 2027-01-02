#include "enum_iterator.h"
#include "enum_map.h"
#include "enum_set.h"
#include "test_enums.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <vector>

using enums::IterateEnum;

namespace {

/**
 * @brief Collects the values of a range.
 * @param range The range
 * @return the values as integers, in iteration order
 */
template <typename E> std::vector<int> values(const IterateEnum<E>& range) {
    std::vector<int> result;
    for (E value : range) {
        result.push_back(static_cast<int>(value));
    }
    return result;
}

} // namespace

TEST_CASE("IterateEnum visits every value within the limits", "[enum]") {
    CHECK(values(IterateEnum<Color>()) == std::vector<int>{0, 1, 2, 3});
    CHECK(values(IterateEnum<Signed>()) == std::vector<int>{-3, -2, -1, 0, 1, 2});
    CHECK(values(IterateEnum<Counted>()) == std::vector<int>{0, 1});
    CHECK(IterateEnum<Sparse>().size() == 130);
}

TEST_CASE("IterateEnum of an explicit range excludes the last value", "[enum]") {
    CHECK(values(IterateEnum<Color>(Color::Green, Color::Yellow)) == std::vector<int>{1, 2});
    CHECK(IterateEnum<Color>(Color::Blue, Color::Blue).empty());
    CHECK(IterateEnum<Color>(Color::Blue, Color::Blue).size() == 0);
}

TEST_CASE("IterateEnum supports reverse and random access", "[enum]") {
    const IterateEnum<Color> range;
    std::vector<Color> reversed(range.rbegin(), range.rend());
    CHECK(reversed == std::vector<Color>{Color::Yellow, Color::Blue, Color::Green, Color::Red});
    CHECK(std::equal(range.crbegin(), range.crend(), reversed.begin()));

    auto it = range.begin();
    CHECK(it[2] == Color::Blue);
    CHECK(*(it + 3) == Color::Yellow);
    CHECK(*(3 + it) == Color::Yellow);
    CHECK(range.end() - range.begin() == 4);
    CHECK(range.begin() - range.end() == -4);
    it += 3;
    CHECK(*it == Color::Yellow);
    it -= 2;
    CHECK(*it == Color::Green);
    CHECK(*(it - 1) == Color::Red);
    CHECK(*it++ == Color::Green);
    CHECK(*it-- == Color::Blue);
    CHECK(*++it == Color::Blue);
    CHECK(*--it == Color::Green);
    CHECK(range.begin() < range.end());
    CHECK(range.cbegin() == range.begin());
    CHECK(range.cend() == range.end());
    CHECK(range.max_size() == 4);
    CHECK_FALSE(range.empty());
    CHECK(std::distance(range.begin(), range.end()) == 4);
}

using enums::EnumIterator;

static_assert(std::random_access_iterator<EnumIterator<Color>>);
static_assert(std::ranges::random_access_range<IterateEnum<Color>>);
static_assert(std::is_same_v<EnumIterator<Wide>::difference_type, std::ptrdiff_t>);

TEST_CASE("Distances of 8-bit enums do not overflow", "[enum]") {
    const IterateEnum<Wide> wide;
    CHECK(wide.size() == 200);
    CHECK(wide.end() - wide.begin() == 200);
    CHECK(wide.begin() - wide.end() == -200);
    CHECK(static_cast<int>(wide.begin()[199]) == 199);

    const IterateEnum<Full> full;
    CHECK(full.size() == 256);
    CHECK_FALSE(full.empty());
    int count = 0;
    for (Full value : full) {
        CHECK(static_cast<int>(value) == count);
        ++count;
    }
    CHECK(count == 256);

    const IterateEnum<FullSigned> fullSigned;
    CHECK(fullSigned.size() == 256);
    CHECK(static_cast<int>(*fullSigned.begin()) == -128);
    CHECK(static_cast<int>(*fullSigned.rbegin()) == 127);
}

TEST_CASE("Ranges of enums without values and reversed bounds are empty", "[enum]") {
    STATIC_REQUIRE(IterateEnum<Empty>().empty());
    STATIC_REQUIRE(IterateEnum<Empty>().size() == 0);
    CHECK(IterateEnum<Empty>().begin() == IterateEnum<Empty>().end());

    const IterateEnum<Color> reversed(Color::Yellow, Color::Red);
    CHECK(reversed.empty());
    CHECK(reversed.size() == 0);
    CHECK(reversed.begin() == reversed.end());
}

TEST_CASE("IterateEnum works in constant expressions", "[enum]") {
    STATIC_REQUIRE(IterateEnum<Color>().size() == 4);
    STATIC_REQUIRE(*IterateEnum<Color>().begin() == Color::Red);
    STATIC_REQUIRE(IterateEnum<Color>().begin()[3] == Color::Yellow);
    STATIC_REQUIRE(EnumIterator<Color>(Color::Blue) == EnumIterator<Color>::fromPosition(2));
    STATIC_REQUIRE(IterateEnum<Color>() == IterateEnum<Color>(Color::Red, static_cast<Color>(4)));
    STATIC_REQUIRE(IterateEnum<Color>(Color::Red, Color::Blue) < IterateEnum<Color>(Color::Green, Color::Blue));
}

// Member types that callers name.
static_assert(std::is_same_v<enums::EnumIterator<Color>::underlying_type, int>);
static_assert(std::is_same_v<enums::EnumIterator<Color>::size_type, std::size_t>);
static_assert(std::is_same_v<enums::EnumIterator<Color>::const_reference, Color>);
static_assert(std::is_same_v<enums::IterateEnum<Color>::underlying_type, int>);
static_assert(std::is_same_v<enums::EnumSet<Color>::iterator::size_type, std::size_t>);
static_assert(std::is_same_v<enums::EnumSet<Color>::iterator::const_reference, Color>);
static_assert(std::is_same_v<enums::EnumMap<Color, int>::iterator::key_type, Color>);
static_assert(std::is_same_v<enums::EnumMap<Color, int>::iterator::mapped_type, int>);
static_assert(std::is_same_v<enums::EnumMap<Color, int>::iterator::size_type, std::size_t>);
static_assert(
    std::is_same_v<enums::EnumMap<Color, int>::const_iterator::const_reference, std::pair<const Color, const int&>>);
