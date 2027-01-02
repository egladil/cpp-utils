#include "enum_set.h"
#include "test_enums.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <compare>
#include <iterator>
#include <utility>
#include <vector>

using enums::EnumSet;

namespace {

/**
 * @brief Collects the elements of a set.
 * @param set The set
 * @return the values as integers, in iteration order
 */
template <typename E> std::vector<int> values(const EnumSet<E>& set) {
    std::vector<int> result;
    for (E value : set) {
        result.push_back(static_cast<int>(value));
    }
    return result;
}

/**
 * @brief Converts an integer to Sparse.
 * @param value The integer
 * @return the enum value
 */
constexpr Sparse at(int value) {
    return static_cast<Sparse>(value);
}

/** @brief Red and yellow. */
constexpr EnumSet<Color> warm = {Color::Red, Color::Yellow};
/** @brief Blue and green. */
constexpr EnumSet<Color> cool = {Color::Blue, Color::Green};

/**
 * @brief Returns one of four sets, in a constant expression.
 * @param which Selects the set
 * @return for 0 none, for 1 all colours, for 2 the complement of red and blue, otherwise blue
 */
constexpr EnumSet<Color> pick(int which) {
    switch (which) {
    case 0: return {};
    case 1: return warm | cool;
    case 2: return ~EnumSet<Color>{Color::Red, Color::Blue};
    default: return {Color::Blue};
    }
}

} // namespace

TEST_CASE("EnumSet works in constant expressions", "[enum]") {
    STATIC_REQUIRE(warm.size() == 2);
    STATIC_REQUIRE(warm.contains(Color::Red));
    STATIC_REQUIRE_FALSE(warm.contains(Color::Blue));
    STATIC_REQUIRE(pick(0).empty());
    STATIC_REQUIRE(pick(1).size() == 4);
    STATIC_REQUIRE(pick(2) == EnumSet<Color>{Color::Green, Color::Yellow});
    STATIC_REQUIRE((warm & cool).empty());
    STATIC_REQUIRE((warm ^ pick(1)) == cool);
}

TEST_CASE("EnumSet inserts, finds and erases", "[enum]") {
    EnumSet<Sparse> set;
    CHECK(set.empty());
    CHECK(set.begin() == set.end());

    auto [it, inserted] = set.insert(Sparse::C);
    CHECK(inserted);
    CHECK(*it == Sparse::C);
    CHECK_FALSE(set.insert(Sparse::C).second);
    CHECK(*set.insert(Sparse::C).first == Sparse::C);
    set.insert({Sparse::D, Sparse::A, Sparse::B});
    CHECK(values(set) == std::vector<int>{1, 5, 70, 130});
    CHECK(set.size() == 4);

    CHECK(set.count(Sparse::B) == 1);
    CHECK(set.count(at(6)) == 0);
    CHECK(*set.find(Sparse::D) == Sparse::D);
    CHECK(set.find(at(6)) == set.end());

    CHECK(set.erase(Sparse::B) == 1);
    CHECK(set.erase(Sparse::B) == 0);
    CHECK(values(set) == std::vector<int>{1, 70, 130});

    auto next = set.erase(set.find(Sparse::C));
    CHECK(*next == Sparse::D);
    CHECK(set.erase(set.begin(), set.end()) == set.end());
    CHECK(set.empty());

    set.insert(Sparse::A);
    set.clear();
    CHECK(set.size() == 0);
}

TEST_CASE("EnumSet rejects values it cannot store", "[enum]") {
    EnumSet<Signed> set;
    auto [it, inserted] = set.insert(Signed::Minus);
    CHECK_FALSE(inserted);
    CHECK(it == set.end());
    CHECK(set.insert(static_cast<Signed>(3)).second == false);
    CHECK(set.empty());
    CHECK(set.count(Signed::Minus) == 0);
    CHECK(set.erase(Signed::Minus) == 0);
    CHECK(set.insert(Signed::Zero).second);
    CHECK(set.insert(set.begin(), Signed::Two) != set.end());
    CHECK(values(set) == std::vector<int>{0, 2});

    CHECK_FALSE(EnumSet<Signed>::inRange(Signed::Minus));
    CHECK(EnumSet<Signed>::inRange(Signed::Two));
    CHECK(EnumSet<Signed>::indexOf(Signed::Two) == 2);
    CHECK(EnumSet<Signed>::FirstValue == 0);
    CHECK(EnumSet<Signed>::EndValue == 3);
    CHECK(EnumSet<Signed>::Count == 3);
    CHECK(set.max_size() == 3);
}

TEST_CASE("EnumSet can be built from ranges and iterators", "[enum]") {
    const std::array<Color, 3> colors = {Color::Yellow, Color::Red, Color::Red};
    const EnumSet<Color> fromRange(colors);
    CHECK(values(fromRange) == std::vector<int>{0, 3});

    EnumSet<Color> set;
    set.insert(colors.begin(), colors.end());
    CHECK(set == fromRange);
    CHECK(set.emplace(Color::Blue).second);
    CHECK(*set.emplace_hint(set.end(), Color::Green) == Color::Green);
    CHECK(set.size() == 4);
}

TEST_CASE("EnumSet iterates in both directions", "[enum]") {
    const EnumSet<Sparse> set = {Sparse::A, Sparse::C, Sparse::D};
    std::vector<Sparse> reversed(set.rbegin(), set.rend());
    CHECK(reversed == std::vector<Sparse>{Sparse::D, Sparse::C, Sparse::A});
    CHECK(std::equal(set.crbegin(), set.crend(), reversed.begin()));
    auto it = set.end();
    CHECK(*--it == Sparse::D);
    CHECK(*it-- == Sparse::D);
    CHECK(*it++ == Sparse::C);
    CHECK(*it == Sparse::D);
    CHECK(set.cbegin() == set.begin());
    CHECK(set.cend() == set.end());
    CHECK(std::distance(set.begin(), set.end()) == 3);
}

TEST_CASE("EnumSet bounds compare values as integers", "[enum]") {
    const EnumSet<Sparse> set = {Sparse::B, Sparse::C};
    CHECK(*set.lower_bound(Sparse::A) == Sparse::B);
    CHECK(*set.lower_bound(Sparse::B) == Sparse::B);
    CHECK(*set.upper_bound(Sparse::B) == Sparse::C);
    CHECK(set.lower_bound(Sparse::D) == set.end());
    CHECK(set.upper_bound(Sparse::C) == set.end());
    CHECK(*set.lower_bound(at(-10)) == Sparse::B);
    CHECK(set.lower_bound(at(1000)) == set.end());

    auto [first, last] = set.equal_range(Sparse::B);
    CHECK(*first == Sparse::B);
    CHECK(*last == Sparse::C);
    auto [none, noneEnd] = set.equal_range(Sparse::D);
    CHECK(none == noneEnd);
    auto [gap, gapEnd] = set.equal_range(at(6));
    CHECK(gap == set.find(Sparse::C));
    CHECK(gapEnd == gap);
}

TEST_CASE("EnumSet set operations, swap and merge", "[enum]") {
    const EnumSet<Sparse> left = {Sparse::A, Sparse::C};
    const EnumSet<Sparse> right = {Sparse::C, Sparse::D};
    CHECK(values(left | right) == std::vector<int>{1, 70, 130});
    CHECK(values(left & right) == std::vector<int>{70});
    CHECK(values(left ^ right) == std::vector<int>{1, 130});
    CHECK((left | right).size() == 3);
    CHECK((left & right).size() == 1);

    EnumSet<Sparse> set = left;
    set |= right;
    CHECK(set == (left | right));
    set &= left;
    CHECK(set == left);
    set ^= right;
    CHECK(set == (left ^ right));

    const EnumSet<Sparse> complement = ~left;
    CHECK(complement.size() == 130 - 2);
    CHECK(complement.contains(at(2)));
    CHECK_FALSE(complement.contains(Sparse::A));
    CHECK(~complement == left);

    EnumSet<Sparse> a = left;
    EnumSet<Sparse> b = right;
    a.swap(b);
    CHECK(a == right);
    CHECK(b == left);
    using std::swap;
    swap(a, b);
    CHECK(a == left);

    a.merge(b);
    CHECK(values(a) == std::vector<int>{1, 70, 130});
    CHECK(values(b) == std::vector<int>{70});
    a.merge(EnumSet<Sparse>{Sparse::B});
    CHECK(a.size() == 4);
    a.merge(a);
    CHECK(a.size() == 4);

    CHECK(left != right);
    CHECK((left < right) != (right < left));
    CHECK(((left <=> left) == 0));
}

static_assert(std::bidirectional_iterator<EnumSet<Color>::iterator>);

TEST_CASE("EnumSet of an enum without values is usable", "[enum]") {
    EnumSet<Empty> set;
    CHECK(EnumSet<Empty>::Count == 0);
    CHECK(set.empty());
    CHECK((~set).empty());
    CHECK(set.begin() == set.end());
    CHECK_FALSE(set.insert(static_cast<Empty>(0)).second);
    CHECK(set.lower_bound(static_cast<Empty>(0)) == set.end());
}

TEST_CASE("EnumSet covers full 8-bit enums", "[enum]") {
    const EnumSet<Full> all = ~EnumSet<Full>{};
    CHECK(all.size() == 256);
    CHECK(all.contains(static_cast<Full>(255)));
    int count = 0;
    for (Full value : all) {
        CHECK(static_cast<int>(value) == count++);
    }
    CHECK(count == 256);
    CHECK(static_cast<int>(*all.rbegin()) == 255);

    const EnumSet<Wide> wide = {static_cast<Wide>(199)};
    CHECK(static_cast<int>(*wide.begin()) == 199);
    CHECK_FALSE(EnumSet<Wide>::inRange(static_cast<Wide>(200)));
    CHECK((~wide).size() == 199);
}

TEST_CASE("Iterators survive insert and erase", "[enum]") {
    EnumSet<Color> set = {Color::Green, Color::Yellow};
    const auto green = set.find(Color::Green);
    set.insert(Color::Red);
    set.erase(Color::Green);
    CHECK(*green == Color::Green);
    auto next = green;
    CHECK(*++next == Color::Yellow);
    CHECK(set.erase(green) == set.end());
    CHECK(set.size() == 2);
}

TEST_CASE("Moving an EnumSet copies it", "[enum]") {
    EnumSet<Color> source = {Color::Red};
    const EnumSet<Color> target = std::move(source);
    CHECK(source == target);
}

TEST_CASE("EnumSet orders by mask words, lowest first", "[enum]") {
    // Red|Yellow is 0b1001 and Blue is 0b0100, so the set with the higher bit is greater.
    CHECK(EnumSet<Color>{Color::Blue} < EnumSet<Color>{Color::Red, Color::Yellow});
    CHECK(EnumSet<Color>{Color::Red, Color::Green} < EnumSet<Color>{Color::Blue});
}

namespace {

/** @brief A class that converts implicitly to Color. */
struct ColorWrapper {
    /** @brief The wrapped colour. */
    Color value;

    /**
     * @brief Converts to the wrapped colour.
     * @return value
     */
    constexpr operator Color() const { return value; }
};

} // namespace

TEST_CASE("EnumSet looks up keys of other types", "[enum]") {
    EnumSet<Color> set = {Color::Green, Color::Yellow};
    CHECK(set.contains(1));
    CHECK_FALSE(set.contains(2));
    CHECK(set.count(3) == 1);
    CHECK(*set.find(1) == Color::Green);
    CHECK(set.find(0) == set.end());
    CHECK(*set.lower_bound(2) == Color::Yellow);
    CHECK(*set.upper_bound(1) == Color::Yellow);
    CHECK(set.equal_range(1).first == set.find(Color::Green));
    CHECK(set.contains(ColorWrapper{Color::Green}));

    const Color green = Color::Green;
    Color yellow = Color::Yellow;
    CHECK(set.contains(green));
    CHECK(set.contains(yellow));
    CHECK(set.count(std::move(yellow)) == 1);
    STATIC_REQUIRE(EnumSet<Color>{Color::Green}.contains(1));
}

TEST_CASE("EnumSet iterators are ordered", "[enum]") {
    const EnumSet<Color> set = {Color::Green, Color::Yellow};
    CHECK(set.begin() < set.end());
    CHECK(set.find(Color::Yellow) > set.find(Color::Green));
    CHECK(((set.begin() <=> set.begin()) == 0));
}

// end() of a set that fills its underlying type must not read as the value 0.
TEST_CASE("EnumSet::erase of end() removes nothing", "[enum]") {
    EnumSet<Full> set = {static_cast<Full>(0)};
    CHECK(set.erase(set.find(static_cast<Full>(7))) == set.end());
    CHECK(set.erase(set.end()) == set.end());
    CHECK(set.size() == 1);
}
