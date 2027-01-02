#include "vector.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>

#if defined(_MSC_VER) && !defined(__clang__)
#define NOINLINE __declspec(noinline)
#else
#define NOINLINE __attribute__((noinline))
#endif

using math::Vector;

namespace {

/**
 * @brief Zeroes whole, writes head, then reads whole.
 * @param whole The vector
 * @param head Alias of its first two elements
 * @return whole's first element, 7 if the write through head is seen
 */
NOINLINE float copyThroughAlias(Vector<float, 4>& whole, Vector<float, 2>& head) {
    Vector<float, 2> replacement;
    replacement[0] = 7;
    replacement[1] = 8;
    const Vector<float, 4> zero;
    whole = zero;
    head = replacement;
    const Vector<float, 4> result = whole;
    return result[0];
}

/**
 * @brief Writes head, then whole, then reads head.
 * @param whole The vector
 * @param head Alias of its first two elements
 * @return head's first element, 3 if the write through whole is seen
 */
NOINLINE float copyIntoWhole(Vector<float, 4>& whole, Vector<float, 2>& head) {
    head = Vector<float, 2>{1, 2};
    whole = Vector<float, 4>{3, 4, 5, 6};
    const Vector<float, 2> result = head;
    return result[0];
}

/**
 * @brief Writes each vector and then its alias in a loop, summing the results.
 * @param vectors The vectors
 * @param count Number of vectors
 * @return the sum of all elements, 5 per vector
 */
NOINLINE double loopThroughAlias(Vector<double, 3>* vectors, std::size_t count) {
    double sum = 0;
    for (std::size_t i = 0; i < count; ++i) {
        Vector<double, 2>& head = vectors[i].asVector<2>();
        vectors[i] = Vector<double, 3>(1.0);
        head = Vector<double, 2>(2.0);
        const Vector<double, 3> copy = vectors[i];
        sum += copy.sum();
    }
    return sum;
}

} // namespace

TEST_CASE("Optimised code sees writes through asVector", "[vector][alias]") {
    Vector<float, 4> whole;
    CHECK(copyThroughAlias(whole, whole.asVector<2>()) == 7);
    CHECK(copyIntoWhole(whole, whole.asVector<2>()) == 3);

    Vector<double, 3> vectors[4];
    CHECK(loopThroughAlias(vectors, 4) == 20);
}
