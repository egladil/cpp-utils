#include "tagged_ptr.h"

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <unordered_set>

TEST_CASE("Hashing a TaggedPtr ignores the tag", "[memory]") {
    int first = 0;
    int second = 0;
    const memory::TaggedPtr<int> plain(&first);
    const memory::TaggedPtr<int> tagged(&first, 5);
    const std::hash<memory::TaggedPtr<int>> hasher;
    CHECK(hasher(plain) == std::hash<int*>{}(&first));
    CHECK(hasher(tagged) == hasher(plain));
    CHECK(hasher(memory::TaggedPtr<int>()) == std::hash<int*>{}(nullptr));

    std::unordered_set<memory::TaggedPtr<int>> set = {plain, tagged, memory::TaggedPtr<int>(&second)};
    CHECK(set.size() == 2);

    const std::hash<memory::TaggedPtr<int, 4>> narrow;
    CHECK(narrow(memory::TaggedPtr<int, 4>(&second, 1)) == std::hash<int*>{}(&second));
}

TEST_CASE("Hashing a TaggedUniquePtr hashes the owned address", "[memory]") {
    memory::TaggedUniquePtr<int> pointer(new int(1));
    int* raw = pointer.get();
    pointer.tag() = 3;
    const std::hash<memory::TaggedUniquePtr<int>> hasher;
    CHECK(hasher(pointer) == std::hash<int*>{}(raw));

    std::unordered_set<memory::TaggedUniquePtr<int>> set;
    set.insert(std::move(pointer));
    CHECK(set.size() == 1);
}
