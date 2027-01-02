#include "scoped_restore.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

using util::ScopedRestore;

static_assert(!std::is_copy_constructible_v<ScopedRestore<int>>);
static_assert(!std::is_move_constructible_v<ScopedRestore<int>>);
static_assert(!std::is_copy_assignable_v<ScopedRestore<int>>);
static_assert(!std::is_move_assignable_v<ScopedRestore<int>>);

TEST_CASE("ScopedRestore assigns and restores", "[util]") {
    int priority = 1;
    {
        ScopedRestore oldPriority(priority, 5);
        CHECK(priority == 5);
        {
            ScopedRestore nested(priority, 9);
            CHECK(priority == 9);
        }
        CHECK(priority == 5);
    }
    CHECK(priority == 1);
}

TEST_CASE("ScopedRestore restores when unwinding", "[util]") {
    std::string value = "old";
    CHECK_THROWS([&] {
        ScopedRestore<std::string> restore(value, "new");
        CHECK(value == "new");
        throw std::runtime_error("x");
    }());
    CHECK(value == "old");
}

TEST_CASE("ScopedRestore moves values", "[util]") {
    auto pointer = std::make_unique<int>(1);
    const int* original = pointer.get();
    {
        ScopedRestore restore(pointer, std::make_unique<int>(2));
        CHECK(*pointer == 2);
    }
    CHECK(pointer.get() == original);
}

namespace {

/** @brief A movable type whose assignment from int throws. */
struct ThrowsOnInt {
    /** @brief Content that must survive a failed assignment. */
    std::string text;

    ThrowsOnInt() = default;
    ThrowsOnInt(ThrowsOnInt&&) = default;
    ThrowsOnInt& operator=(ThrowsOnInt&&) = default;

    /**
     * @brief Always throws.
     * @return nothing; std::runtime_error is thrown
     */
    ThrowsOnInt& operator=(int) { throw std::runtime_error("assign"); }
};

} // namespace

TEST_CASE("ScopedRestore puts the value back when assigning throws", "[util]") {
    ThrowsOnInt value;
    value.text = std::string(100, 'x');
    CHECK_THROWS_AS((util::ScopedRestore<ThrowsOnInt>(value, 1)), std::runtime_error);
    CHECK(value.text == std::string(100, 'x'));
}
