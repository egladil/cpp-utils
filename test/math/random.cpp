#include "random.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("discreteDistribution is built from weights", "[random]") {
    const std::vector<int> weights = {1, 0, 3};
    const auto distribution = math::discreteDistribution(weights.begin(), weights.end());
    CHECK(distribution.probabilities() == std::vector<double>{0.25, 0.0, 0.75});

    const float raw[] = {2, 2};
    auto sized = math::discreteDistribution<std::size_t>(std::begin(raw), std::end(raw));
    CHECK(sized.probabilities() == std::vector<double>{0.5, 0.5});
}

TEST_CASE("discreteDistribution of nothing always draws 0", "[random]") {
    const std::vector<double> weights;
    auto distribution = math::discreteDistribution(weights.begin(), weights.end());
    std::mt19937 random(1);
    for (int i = 0; i < 10; ++i) {
        CHECK(distribution(random) == 0);
    }
}

TEST_CASE("pickRandom picks every element", "[random]") {
    std::vector<int> values = {1, 2, 3, 4};
    std::mt19937 random(1);
    std::set<int> seen;
    for (int i = 0; i < 200; ++i) {
        seen.insert(math::pickRandom(values, random));
    }
    CHECK(seen == std::set<int>{1, 2, 3, 4});

    int& picked = math::pickRandom(values, random);
    CHECK((&picked >= values.data() && &picked < values.data() + values.size()));
    const std::array<std::string, 2> names = {"a", "b"};
    CHECK_FALSE(math::pickRandom(names, random).empty());
}

TEST_CASE("pickRandom with one element leaves the engine alone", "[random]") {
    const std::array<int, 1> one = {5};
    std::mt19937 random(1);
    const std::mt19937 before = random;
    CHECK(math::pickRandom(one, random) == 5);
    CHECK(random == before);
}

TEST_CASE("pickRandom uses the given distribution", "[random]") {
    const std::vector<int> values = {10, 20, 30};
    std::mt19937 random(1);
    CHECK(math::pickRandom(values, [](std::mt19937&) { return std::size_t{2}; }, random) == 30);
    const std::array<int, 3> weights = {0, 1, 0};
    auto distribution = math::discreteDistribution(weights.begin(), weights.end());
    CHECK(math::pickRandom(values, distribution, random) == 20);
}

TEST_CASE("pickRandom throws on an empty collection or a bad index", "[random]") {
    std::vector<int> empty;
    std::mt19937 random(1);
    const std::mt19937 before = random;
    CHECK_THROWS_AS(math::pickRandom(empty, random), std::out_of_range);
    CHECK_THROWS_AS(math::pickRandom(empty, [](std::mt19937&) { return std::size_t{0}; }, random), std::out_of_range);
    CHECK(random == before);
    const std::vector<int> values = {1, 2};
    CHECK_THROWS_AS(math::pickRandom(values, [](std::mt19937&) { return std::size_t{2}; }, random), std::out_of_range);
}

TEST_CASE("pickRandom accepts any distribution result that converts to an index", "[random]") {
    const std::vector<int> values = {10, 20};
    std::mt19937 random(1);

    CHECK(math::pickRandom(values, [](std::mt19937&) { return true; }, random) == 20);
    CHECK(math::pickRandom(values, std::bernoulli_distribution(1.0), random) == 20);
    enum Index { Second = 1 };
    CHECK(math::pickRandom(values, [](std::mt19937&) { return Second; }, random) == 20);
    CHECK_THROWS_AS(math::pickRandom(values, [](std::mt19937&) { return -1; }, random), std::out_of_range);
}

namespace {

/** @brief An engine that is not a std::uniform_random_bit_generator: it has no min() or max(). */
struct Counter {
    /** @brief The next number to hand out. */
    int next = 0;
};

} // namespace

// A distribution may be given any engine it accepts.
TEST_CASE("pickRandom with a distribution accepts any engine the distribution does", "[random]") {
    static_assert(!std::uniform_random_bit_generator<Counter>);
    const std::vector<int> values = {10, 20, 30};
    Counter counter;
    const auto distribution = [](Counter& engine) { return engine.next++; };

    CHECK(math::pickRandom(values, distribution, counter) == 10);
    CHECK(math::pickRandom(values, distribution, counter) == 20);
}
