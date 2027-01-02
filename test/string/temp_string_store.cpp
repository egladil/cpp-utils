#include "temp_string_store.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std::string_view_literals;
using str::TempStringStore;

static_assert(!std::is_copy_constructible_v<TempStringStore<>>);
static_assert(!std::is_move_constructible_v<TempStringStore<>>);
static_assert(!std::is_copy_assignable_v<TempStringStore<>>);
static_assert(!std::is_move_assignable_v<TempStringStore<>>);

namespace {

/**
 * @brief Checks that a null character follows a view.
 * @param view View into a buffer
 * @return true if terminated
 */
bool terminated(std::string_view view) {
    return view.data()[view.size()] == '\0';
}

} // namespace

TEST_CASE("TempStringStore copies strings of every size", "[string]") {
    TempStringStore<> store;
    for (std::size_t size : {0u, 1u, 15u, 31u, 32u, 100u, 511u, 512u, 1023u, 1024u, 5000u}) {
        std::string source(size, 'a');
        const std::string_view view = store.store(source);
        CHECK(view == source);
        CHECK(view.data() != source.data());
        CHECK(terminated(view));
        source.assign(size, 'b');
        CHECK(view == std::string(size, 'a'));
    }
}

TEST_CASE("TempStringStore views stay valid as more strings are stored", "[string]") {
    TempStringStore<64, 128> store;
    std::vector<std::pair<std::string_view, std::string>> stored;
    for (int i = 0; i < 2000; ++i) {
        std::string text(static_cast<std::size_t>(i % 200), static_cast<char>('a' + i % 26));
        std::string_view view = i % 2 == 0 ? store.store(text) : store.store(std::string(text));
        stored.emplace_back(view, std::move(text));
    }
    for (const auto& [view, text] : stored) {
        REQUIRE(view == text);
        REQUIRE(terminated(view));
    }
}

TEST_CASE("TempStringStore handles literals and embedded nulls", "[string]") {
    TempStringStore<> store;
    CHECK(store.store("ab") == "ab"sv);
    CHECK(store.store("ab").size() == 2);
    const char* pointer = "pointer";
    CHECK(store.store(pointer) == "pointer"sv);
    char array[] = "array";
    CHECK(store.store(array).size() == 5);
    CHECK(store.store("a\0b"sv) == "a\0b"sv);
    CHECK(store.store(std::string("c\0d", 3)) == "c\0d"sv);
    const std::string_view part = std::string_view("abcdef").substr(1, 3);
    CHECK(store.store(part) == "bcd"sv);
    CHECK(terminated(store.store(part)));
}

TEST_CASE("TempStringStore takes over the buffer of a long temporary", "[string]") {
    TempStringStore<> store;
    std::string source(5000, 'x');
    const char* buffer = source.data();
    const std::string_view view = store.store(std::move(source));
    CHECK(view.data() == buffer);
}

TEST_CASE("TempStringStore can be cleared and reused", "[string]") {
    TempStringStore<40, 64> store;
    for (int round = 0; round < 3; ++round) {
        std::vector<std::string_view> views;
        for (int i = 0; i < 50; ++i) {
            views.push_back(store.store("0123456789"));
        }
        for (std::string_view view : views) {
            REQUIRE(view == "0123456789"sv);
        }
        store.clear();
    }
}

TEST_CASE("TempStringStore works without an internal buffer", "[string]") {
    TempStringStore<0, 64> store;
    CHECK(store.store("short") == "short"sv);
    CHECK(store.store(std::string(200, 'y')) == std::string(200, 'y'));
}

namespace {

/** @brief A class whose string view and pointer conversions give different text. */
struct ViewAndPointer {
    /** @brief The text of the view. */
    std::string text;

    /**
     * @brief Length of the text.
     * @return the length
     */
    std::size_t size() const { return text.size(); }
    /**
     * @brief Views the text.
     * @return a view of text
     */
    operator std::string_view() const { return text; }
    /**
     * @brief Gives a pointer to other characters.
     * @return the literal "the pointer"
     */
    operator const char*() const { return "the pointer"; }
};

} // namespace

// A class converting to both string_view and const char* is stored through its string_view.
TEST_CASE("TempStringStore takes a class converting to a view and a pointer as a view", "[string]") {
    TempStringStore<> store;
    const ViewAndPointer source{std::string("with\0null", 9)};
    CHECK(store.store(source) == std::string_view("with\0null", 9));
    CHECK(store.store(ViewAndPointer{"temporary"}) == "temporary"sv);
}
