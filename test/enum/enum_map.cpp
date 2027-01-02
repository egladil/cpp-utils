#include "enum_map.h"
#include "test_enums.h"
#include "tracked.h"

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

using enums::EnumMap;

namespace {

/**
 * @brief Collects the keys of a map.
 * @param map The map
 * @return the keys as integers, in iteration order
 */
template <typename K, typename T> std::vector<int> keys(const EnumMap<K, T>& map) {
    std::vector<int> result;
    for (auto [key, value] : map) {
        result.push_back(static_cast<int>(key));
    }
    return result;
}

/**
 * @brief Looks up a key, with a fallback.
 * @param map The map
 * @param key The key
 * @param fallback Returned if the key is absent
 * @return a reference to the value or to fallback
 */
template <typename K, typename V> const V& findOr(const EnumMap<K, V>& map, K key, const V& fallback) {
    auto it = map.find(key);
    return it != map.end() ? it->second : fallback;
}

using Names = EnumMap<Color, std::string>;

} // namespace

TEST_CASE("EnumMap inserts without overwriting", "[enum]") {
    Names map;
    CHECK(map.empty());
    CHECK(map.max_size() == 4);

    auto [it, inserted] = map.insert({Color::Blue, "blue"});
    CHECK(inserted);
    CHECK(it->first == Color::Blue);
    CHECK((*it).second == "blue");
    CHECK_FALSE(map.insert({Color::Blue, "other"}).second);
    CHECK(map.at(Color::Blue) == "blue");

    CHECK(map.emplace(Color::Red, "red").second);
    CHECK_FALSE(map.emplace(std::pair{Color::Red, "other"}).second);
    CHECK(map.try_emplace(Color::Green, 3, 'g').second);
    CHECK(map.at(Color::Green) == "ggg");
    CHECK(map.emplace(std::piecewise_construct, std::forward_as_tuple(Color::Yellow), std::forward_as_tuple(2, 'y'))
              .second);
    CHECK(map.at(Color::Yellow) == "yy");
    CHECK(map.size() == 4);
    CHECK(keys(map) == std::vector<int>{0, 1, 2, 3});
}

TEST_CASE("EnumMap hint and range overloads", "[enum]") {
    const std::vector<std::pair<const Color, std::string>> source = {{Color::Blue, "b"}, {Color::Blue, "x"}};
    Names map(source.begin(), source.end());
    CHECK(map.at(Color::Blue) == "b");
    map.insert(source.begin(), source.end());
    CHECK(map.size() == 1);

    const std::pair<const Color, std::string> red{Color::Red, "r"};
    CHECK(map.insert(map.cend(), red)->second == "r");
    CHECK(map.insert(map.cend(), {Color::Green, "g"})->second == "g");
    CHECK(map.insert(std::pair<Color, const char*>{Color::Yellow, "y"}).second);
    CHECK(map.emplace_hint(map.cend(), Color::Yellow, "z")->second == "y");
    CHECK(map.try_emplace(map.cend(), Color::Yellow, "z")->second == "y");
    CHECK(map.insert_or_assign(map.cend(), Color::Yellow, "w")->second == "w");
    CHECK_FALSE(map.insert_or_assign(Color::Yellow, "v").second);
    CHECK(map.at(Color::Yellow) == "v");
    map.erase(Color::Yellow);
    CHECK(map.insert_or_assign(Color::Yellow, "u").second);
}

TEST_CASE("EnumMap element access", "[enum]") {
    Names map = {{Color::Green, "g"}, {Color::Green, "x"}};
    CHECK(map.at(Color::Green) == "g");
    CHECK(map[Color::Red].empty());
    map[Color::Red] += "r";
    CHECK(std::as_const(map).at(Color::Red) == "r");
    CHECK_THROWS_AS(map.at(Color::Blue), std::out_of_range);
    CHECK_THROWS_AS(std::as_const(map).at(Color::Blue), std::out_of_range);
    CHECK(findOr(map, Color::Blue, std::string("none")) == "none");
    CHECK(findOr(map, Color::Red, std::string("none")) == "r");
    CHECK(map.count(Color::Red) == 1);
    CHECK(map.count(Color::Blue) == 0);
    CHECK(map.contains(Color::Red));
}

TEST_CASE("EnumMap of sets moves its values", "[enum]") {
    EnumMap<Color, std::unordered_set<int>> map;
    map[Color::Blue].emplace(1);
    map[Color::Blue].emplace(2);
    EnumMap<Color, std::unordered_set<int>> moved(std::move(map));
    CHECK(moved.at(Color::Blue).size() == 2);
    EnumMap<Color, std::unordered_set<int>> assigned;
    assigned = std::move(moved);
    CHECK(assigned.at(Color::Blue).size() == 2);
}

TEST_CASE("EnumMap rejects keys it cannot store", "[enum]") {
    EnumMap<Signed, int> map;
    CHECK_THROWS_AS(map[Signed::Minus], std::out_of_range);
    CHECK_THROWS_AS(map.insert({Signed::Minus, 1}), std::out_of_range);
    CHECK_THROWS_AS(map.emplace(Signed::Minus, 1), std::out_of_range);
    CHECK_THROWS_AS(map.try_emplace(Signed::Minus, 1), std::out_of_range);
    CHECK_THROWS_AS(map.insert_or_assign(Signed::Minus, 1), std::out_of_range);
    CHECK_THROWS_AS((EnumMap<Signed, int>{{Signed::Zero, 1}, {Signed::Minus, 2}}), std::out_of_range);
    CHECK(map.empty());
    CHECK_FALSE(map.contains(Signed::Minus));
    CHECK(map.count(Signed::Minus) == 0);
    CHECK(map.find(Signed::Minus) == map.end());
    CHECK(map.erase(Signed::Minus) == 0);
}

TEST_CASE("EnumMap iterators", "[enum]") {
    EnumMap<Color, int> map = {{Color::Yellow, 3}, {Color::Green, 1}};
    for (auto it = map.begin(); it != map.end(); ++it) {
        it->second *= 10;
    }
    CHECK(map.at(Color::Yellow) == 30);

    auto it = map.begin();
    CHECK((it++)->first == Color::Green);
    CHECK((it--)->first == Color::Yellow);
    CHECK(it->first == Color::Green);
    CHECK((++it)->first == Color::Yellow);
    CHECK((--it)->first == Color::Green);

    EnumMap<Color, int>::const_iterator constIt = map.begin();
    CHECK(constIt == map.begin());
    CHECK(map.cbegin() == std::as_const(map).begin());
    CHECK(map.cend() != constIt);
    CHECK(map.rbegin()->first == Color::Yellow);
    CHECK(std::as_const(map).rbegin()->first == Color::Yellow);
    CHECK(map.crbegin()->first == Color::Yellow);
    auto last = map.rend();
    CHECK((--last)->first == Color::Green);
    auto constLast = std::as_const(map).rend();
    CHECK((--constLast)->first == Color::Green);
    auto explicitLast = map.crend();
    CHECK((--explicitLast)->first == Color::Green);
    static_assert(std::is_same_v<decltype((constIt->second)), const int&>);
}

TEST_CASE("EnumMap erase and bounds", "[enum]") {
    EnumMap<Color, int> map = {{Color::Red, 0}, {Color::Green, 1}, {Color::Blue, 2}, {Color::Yellow, 3}};
    CHECK(map.erase(Color::Red) == 1);
    CHECK(map.erase(Color::Red) == 0);
    CHECK(map.lower_bound(Color::Red)->first == Color::Green);
    CHECK(map.upper_bound(Color::Green)->first == Color::Blue);
    CHECK(std::as_const(map).lower_bound(Color::Blue)->first == Color::Blue);
    CHECK(std::as_const(map).upper_bound(Color::Yellow) == std::as_const(map).end());
    auto [first, last] = map.equal_range(Color::Green);
    CHECK(first->first == Color::Green);
    CHECK(last->first == Color::Blue);
    auto [none, noneEnd] = std::as_const(map).equal_range(Color::Red);
    CHECK(none == noneEnd);
    map.erase(Color::Green);
    auto [gap, gapEnd] = map.equal_range(Color::Green);
    CHECK(gap->first == Color::Blue);
    CHECK(gapEnd == gap);
    map[Color::Green] = 1;

    CHECK(map.erase(map.begin())->first == Color::Blue);
    CHECK(map.erase(map.cbegin())->first == Color::Yellow);
    map[Color::Red] = 0;
    CHECK(map.erase(map.cbegin(), map.cend()) == map.end());
    CHECK(map.empty());

    map = {{Color::Red, 5}, {Color::Green, 6}, {Color::Blue, 7}};
    CHECK(erase_if(map, [](const auto& entry) { return entry.second % 2 == 1; }) == 2);
    CHECK(keys(map) == std::vector<int>{1});
    map.clear();
    CHECK(map.size() == 0);
}

TEST_CASE("EnumMap copies, swaps and merges", "[enum]") {
    const Names original = {{Color::Red, "r"}, {Color::Blue, "b"}};
    Names copy = original;
    CHECK(copy == original);
    copy[Color::Red] = "changed";
    CHECK(copy != original);
    copy = original;
    CHECK(copy == original);
    const Names& self = copy;
    copy = self;
    CHECK(copy == original);

    Names other = {{Color::Green, "g"}};
    copy.swap(other);
    CHECK(keys(copy) == std::vector<int>{1});
    CHECK(other == original);
    swap(copy, other);
    CHECK(copy == original);
    copy.swap(copy);
    CHECK(copy == original);

    Names source = {{Color::Red, "other"}, {Color::Green, "g"}};
    copy.merge(source);
    CHECK(copy.at(Color::Red) == "r");
    CHECK(copy.at(Color::Green) == "g");
    CHECK(keys(source) == std::vector<int>{0});
    copy.merge(Names{{Color::Yellow, "y"}});
    CHECK(copy.size() == 4);
}

TEST_CASE("EnumMap ordering is lexicographical in key order", "[enum]") {
    using Map = EnumMap<Color, int>;
    CHECK(Map{{Color::Red, 1}} < Map{{Color::Green, 0}});
    CHECK(Map{{Color::Red, 1}} < Map{{Color::Red, 2}});
    CHECK(Map{{Color::Red, 1}} < Map{{Color::Red, 1}, {Color::Green, 0}});
    CHECK(((Map{} <=> Map{}) == 0));
    CHECK(Map{} == Map{});
}

TEST_CASE("EnumMap holds move-only values", "[enum]") {
    EnumMap<Color, std::unique_ptr<int>> map;
    map.try_emplace(Color::Red, std::make_unique<int>(1));
    map[Color::Green] = std::make_unique<int>(2);
    map.insert_or_assign(Color::Blue, std::make_unique<int>(3));
    map.insert({Color::Yellow, std::make_unique<int>(4)});

    auto moved = std::move(map);
    CHECK(map.empty());
    CHECK(*moved.at(Color::Yellow) == 4);
    map = std::move(moved);
    CHECK(moved.empty());
    CHECK(*map.at(Color::Red) == 1);
    moved.swap(map);
    CHECK(*moved.at(Color::Blue) == 3);
    map.merge(moved);
    CHECK(map.size() == 4);
    static_assert(!std::is_copy_constructible_v<std::unique_ptr<int>>);
}

TEST_CASE("EnumMap constructs and destroys each value once", "[enum]") {
    Tracked::reset();
    {
        EnumMap<Color, Tracked> map;
        CHECK(Tracked::alive == 0);
        map.try_emplace(Color::Red, 1);
        map.try_emplace(Color::Red, 2);
        CHECK(Tracked::constructed == 1);
        map.try_emplace(Color::Green, 3);
        map.erase(Color::Red);
        CHECK(Tracked::alive == 1);
        EnumMap<Color, Tracked> copy = map;
        CHECK(Tracked::alive == 2);
        EnumMap<Color, Tracked> moved = std::move(copy);
        CHECK(Tracked::alive == 2);
        moved = map;
        CHECK(Tracked::alive == 2);
        moved.clear();
        CHECK(Tracked::alive == 1);
    }
    CHECK(Tracked::alive == 0);
    CHECK(Tracked::constructed == Tracked::destroyed);
}

TEST_CASE("EnumMap cleans up when a value throws", "[enum]") {
    Tracked::reset();
    {
        EnumMap<Color, Tracked> map;
        map.try_emplace(Color::Red, 1);
        map.try_emplace(Color::Green, 2);

        Tracked::throwAfter = 0;
        CHECK_THROWS_AS(map.try_emplace(Color::Blue, 3), std::runtime_error);
        CHECK(map.size() == 2);
        CHECK_FALSE(map.contains(Color::Blue));

        Tracked::throwAfter = 1;
        CHECK_THROWS_AS((EnumMap<Color, Tracked>(map)), std::runtime_error);
        CHECK(Tracked::alive == 2);

        EnumMap<Color, Tracked> target;
        target.try_emplace(Color::Yellow, 4);
        Tracked::throwAfter = 1;
        CHECK_THROWS_AS(target = map, std::runtime_error);
        CHECK(target.size() == 1);
        CHECK(target.contains(Color::Red));
        CHECK(Tracked::alive == 3);
        Tracked::throwAfter = -1;
    }
    CHECK(Tracked::alive == 0);
}

static_assert(std::is_same_v<EnumMap<Color, int>::reference, std::pair<const Color, int&>>);
static_assert(std::is_same_v<EnumMap<Color, int>::const_reference, std::pair<const Color, const int&>>);
#if defined(__cpp_lib_ranges_zip)
static_assert(std::ranges::bidirectional_range<EnumMap<Color, int>>);
#endif

TEST_CASE("EnumMap of an enum without values is usable", "[enum]") {
    EnumMap<Empty, std::string> map;
    CHECK(map.empty());
    CHECK(map.max_size() == 0);
    CHECK(map.begin() == map.end());
    CHECK_THROWS_AS(map[static_cast<Empty>(0)], std::out_of_range);
}

TEST_CASE("EnumMap covers full 8-bit enums", "[enum]") {
    EnumMap<Full, int> map;
    for (int i = 0; i < 256; ++i) {
        map[static_cast<Full>(i)] = i;
    }
    CHECK(map.size() == 256);
    int expected = 0;
    for (auto [key, value] : map) {
        CHECK(static_cast<int>(key) == expected);
        CHECK(value == expected++);
    }
    CHECK(expected == 256);
}

TEST_CASE("EnumMap emplace leaves its arguments alone when the key exists", "[enum]") {
    EnumMap<Color, std::unique_ptr<int>> map;
    map.try_emplace(Color::Red, std::make_unique<int>(1));
    auto value = std::make_unique<int>(2);
    CHECK_FALSE(map.try_emplace(Color::Red, std::move(value)).second);
    CHECK_FALSE(map.emplace(Color::Red, std::move(value)).second);
    CHECK(value != nullptr);
}

TEST_CASE("EnumMap insert keeps references and iterators", "[enum]") {
    EnumMap<Color, int> map = {{Color::Blue, 2}};
    const int* address = &map.at(Color::Blue);
    const auto it = map.find(Color::Blue);
    map[Color::Red] = 0;
    map[Color::Yellow] = 3;
    map.erase(Color::Red);
    CHECK(&map.at(Color::Blue) == address);
    CHECK(it->second == 2);
}

TEST_CASE("EnumMap orders against what converts to it", "[enum]") {
    const EnumMap<Color, int> small = {{Color::Red, 1}};
    const EnumMap<Color, int> big = {{Color::Red, 2}};
    CHECK(small < std::ref(big));
    CHECK(small == std::ref(small));
}

TEST_CASE("EnumMap erase_if takes what converts to the map", "[enum]") {
    EnumMap<Color, int> map = {{Color::Red, 1}, {Color::Green, 2}};
    CHECK(erase_if(std::ref(map), [](const auto& entry) { return entry.second == 1; }) == 1);
    CHECK(map.size() == 1);
}
