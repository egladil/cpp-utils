#include "scoped_clear.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <type_traits>
#include <vector>

using util::ScopedClear;

static_assert(!std::is_copy_constructible_v<ScopedClear<std::vector<int>>>);
static_assert(!std::is_move_constructible_v<ScopedClear<std::vector<int>>>);
static_assert(!std::is_copy_assignable_v<ScopedClear<std::vector<int>>>);
static_assert(!std::is_convertible_v<std::vector<int>&, ScopedClear<std::vector<int>>>);

TEST_CASE("ScopedClear clears on destruction only", "[util]") {
    std::vector<int> values = {1, 2};
    {
        ScopedClear clear(values);
        values.push_back(3);
        CHECK(values.size() == 3);
    }
    CHECK(values.empty());
}

TEST_CASE("ScopedClear clears when unwinding", "[util]") {
    std::vector<int> values = {1};
    CHECK_THROWS([&] {
        ScopedClear<std::vector<int>> clear(values);
        throw std::runtime_error("x");
    }());
    CHECK(values.empty());
}
