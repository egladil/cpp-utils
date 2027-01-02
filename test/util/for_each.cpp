#include "for_each.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>

using util::forEachInvoke;
using util::ForEachResult;

namespace {

/** @brief Accumulates through a member function. */
struct Counter {
    /** @brief Sum of the added values. */
    int total = 0;

    /**
     * @brief Adds to the total.
     * @param value The addend
     */
    void add(int value) { total += value; }
};

} // namespace

TEST_CASE("forEachInvoke normalises the callback result", "[util]") {
    int calls = 0;
    CHECK(forEachInvoke([&] { ++calls; }) == ForEachResult::Continue);
    CHECK(forEachInvoke(
              [&](bool keep) {
                  ++calls;
                  return keep;
              },
              true) == ForEachResult::Continue);
    CHECK(forEachInvoke(
              [&](bool keep) {
                  ++calls;
                  return keep;
              },
              false) == ForEachResult::Break);
    CHECK(forEachInvoke([&] {
              ++calls;
              return ForEachResult::Break;
          }) == ForEachResult::Break);
    CHECK(forEachInvoke([&] {
              ++calls;
              return ForEachResult::Continue;
          }) == ForEachResult::Continue);
    CHECK(calls == 5);
}

TEST_CASE("forEachInvoke forwards like std::invoke", "[util]") {
    Counter counter;
    CHECK(forEachInvoke(&Counter::add, counter, 4) == ForEachResult::Continue);
    CHECK(counter.total == 4);

    std::string name = "x";
    forEachInvoke([](std::string& out, int&& extra) { out += std::to_string(extra); }, name, 1);
    CHECK(name == "x1");
    forEachInvoke([](std::unique_ptr<int> value) { CHECK(*value == 2); }, std::make_unique<int>(2));
}
