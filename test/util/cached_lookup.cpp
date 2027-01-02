#include "cached_lookup.h"

#include <catch2/catch_test_macros.hpp>
#include <optional>

#include <stdexcept>
#include <string>

using util::cachedLookup;
using util::CachedLookup;

TEST_CASE("CachedLookup looks a value up once, on first use", "[util]") {
    int calls = 0;
    auto lookup = cachedLookup<std::string>([&] {
        ++calls;
        return std::string("value");
    });
    CHECK(calls == 0);
    CHECK(lookup.get() == "value");
    std::string& reference = lookup;
    CHECK(reference == "value");
    CHECK(lookup->size() == 5);
    CHECK(calls == 1);

    lookup.get() = "changed";
    CHECK(lookup.get() == "changed");
}

TEST_CASE("CachedLookup of a reference caches the address", "[util]") {
    std::string target = "a";
    int calls = 0;
    auto lookup = cachedLookup<std::string&>([&]() -> std::string& {
        ++calls;
        return target;
    });
    CHECK(&lookup.get() == &target);
    target = "b";
    CHECK(lookup->front() == 'b');
    CHECK(calls == 1);
}

TEST_CASE("A lookup that throws is retried", "[util]") {
    int calls = 0;
    auto lookup = cachedLookup<int>([&] {
        if (++calls == 1) {
            throw std::runtime_error("first");
        }
        return calls;
    });
    CHECK_THROWS_AS(lookup.get(), std::runtime_error);
    CHECK(lookup.get() == 2);
    CHECK(lookup.get() == 2);
}

TEST_CASE("CachedLookup can be constructed directly", "[util]") {
    int (*function)() = [] { return 3; };
    CachedLookup<int, int (*)()> lookup = function;
    CHECK(lookup.get() == 3);
}

// A lookup may return an optional of the value.
TEST_CASE("CachedLookup takes a lookup that returns an optional", "[util]") {
    int calls = 0;
    auto lookup = cachedLookup<std::string>([&]() -> std::optional<std::string> {
        if (++calls == 1) {
            return std::nullopt;
        }
        return "found";
    });
    CHECK_THROWS_AS(lookup.get(), std::bad_optional_access);
    CHECK(lookup.get() == "found");
    CHECK(lookup.get() == "found");
    CHECK(calls == 2);
}

TEST_CASE("CachedLookup of a reference type accepts a derived object", "[util]") {
    struct Base {};
    struct Derived : Base {};
    static Derived object;
    auto lookup = cachedLookup<const Base&>([]() -> Derived& { return object; });
    CHECK(&lookup.get() == &object);
}
