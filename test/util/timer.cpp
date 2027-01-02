#include "timer.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <thread>
#include <type_traits>

using util::ScopedTimer;

static_assert(!std::is_copy_constructible_v<ScopedTimer<>>);
static_assert(!std::is_move_constructible_v<ScopedTimer<>>);
static_assert(!std::is_copy_assignable_v<ScopedTimer<>>);

namespace {

/** @brief A payload type for a timer. */
struct Data {
    /** @brief Starts at 0. */
    int count = 0;
};

} // namespace

TEST_CASE("ScopedTimer keeps a stack of current timers", "[util]") {
    CHECK(ScopedTimer<>::get() == nullptr);
    {
        ScopedTimer<> outer;
        CHECK(ScopedTimer<>::get() == &outer);
        {
            ScopedTimer<> inner;
            CHECK(ScopedTimer<>::get() == &inner);
            CHECK(inner.getStart() >= outer.getStart());
        }
        CHECK(ScopedTimer<>::get() == &outer);
    }
    CHECK(ScopedTimer<>::get() == nullptr);
}

TEST_CASE("ScopedTimer is per type and per thread, and carries data", "[util]") {
    ScopedTimer<Data> timer;
    CHECK(timer.data.count == 0);
    ScopedTimer<Data>::get()->data.count = 3;
    CHECK(timer.data.count == 3);
    CHECK(ScopedTimer<int>::get() == nullptr);

    const ScopedTimer<Data>* seen = &timer;
    std::thread([&] { seen = ScopedTimer<Data>::get(); }).join();
    CHECK(seen == nullptr);
}

TEST_CASE("ScopedTimer measures run time", "[util]") {
    const auto before = ScopedTimer<>::Clock::now();
    ScopedTimer<> timer;
    CHECK(timer.getStart() >= before);
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    CHECK(timer.getRunTime() >= std::chrono::milliseconds(2));
}
