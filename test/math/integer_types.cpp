#include "integer_types.h"
#include "concepts.h"
#include "functions.h"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

// Catch2 cannot print all of these types, so every comparison is made to bool inside the checks.

namespace {

/**
 * @brief Converts an int to T.
 * @param value The int
 * @return value as T
 */
template <typename T> constexpr T make(int value) {
    return static_cast<T>(value);
}

/**
 * @brief Lowest value of an Integer type.
 * @return the lowest value
 */
template <typename T> constexpr T lowest() {
    if constexpr (math::isSignedInteger<T>) {
        return static_cast<T>(-math::maxInteger<T> - make<T>(1));
    } else {
        return make<T>(0);
    }
}

/**
 * @brief Number of value bits of T.
 * @return the number of bits, without the sign bit
 */
template <typename T> constexpr int magnitudeBits() {
    int bits = 0;
    for (T rest = math::maxInteger<T>; rest != make<T>(0); rest = static_cast<T>(rest >> 1)) {
        ++bits;
    }
    return bits;
}

/**
 * @brief Checks root * root <= value < (root + 1) * (root + 1) without overflow.
 * @param root Candidate root
 * @param value The value, not negative
 * @return true if root is the square root rounded down
 */
template <typename T> constexpr bool isFloorSqrt(T root, T value) {
    const T one = make<T>(1);
    if (value == make<T>(0)) {
        return root == make<T>(0);
    }
    if (root < one || root > static_cast<T>(value / root)) {
        return false;
    }
    const T next = static_cast<T>(root + one);
    return next < one || next > static_cast<T>(value / next);
}

/**
 * @brief Checks math::sqrt at a square and at its two neighbours.
 * @param root A positive root whose square fits in T
 * @return true if all roots are right
 */
template <typename T> constexpr bool checkPerfectSquare(T root) {
    const T one = make<T>(1);
    const T square = static_cast<T>(root * root);
    bool ok = math::sqrt(square) == root;
    ok = ok && math::sqrt(static_cast<T>(square - one)) == static_cast<T>(root - one);
    if (square != math::maxInteger<T>) {
        ok = ok && math::sqrt(static_cast<T>(square + one)) == (root == one ? one : root);
    }
    return ok;
}

/**
 * @brief Checks math::sqrt at the edges of T and at selected values.
 * @return true if all roots are right
 */
template <typename T> constexpr bool checkSqrt() {
    const T zero = make<T>(0);
    const T one = make<T>(1);
    const T largest = math::maxInteger<T>;
    const T largestRoot = math::sqrt(largest);

    bool ok = math::sqrt(zero) == zero && math::sqrt(one) == one;
    ok = ok && isFloorSqrt(largestRoot, largest);
    ok = ok && isFloorSqrt(math::sqrt(static_cast<T>(largest - one)), static_cast<T>(largest - one));
    for (int bit = 1; bit < magnitudeBits<T>() / 2; ++bit) {
        const T power = static_cast<T>(one << bit);
        ok = ok && checkPerfectSquare(power) && checkPerfectSquare(static_cast<T>(power + one));
    }
    ok = ok && checkPerfectSquare(largestRoot) && checkPerfectSquare(static_cast<T>(largestRoot - one));
    for (T value = largest; value > zero; value = static_cast<T>(value / make<T>(3))) {
        ok = ok && isFloorSqrt(math::sqrt(value), value);
    }
    if constexpr (math::isSignedInteger<T>) {
        const T minusOne = make<T>(-1);
        ok = ok && math::sqrt(minusOne) == minusOne && math::sqrt(lowest<T>()) == minusOne;
        ok = ok && math::sqrt(static_cast<T>(lowest<T>() + one)) == minusOne;
    }
    return ok;
}

/**
 * @brief Checks math::sqrt at consecutive values of a type of at most 16 bits.
 * @param offset Distance of the first value from the lowest one
 * @param count Number of values
 * @return true if all roots are right
 */
template <typename T> constexpr bool checkSqrtRange(std::int32_t offset, std::int32_t count) {
    const std::int32_t first = static_cast<std::int32_t>(lowest<T>()) + offset;
    for (std::int32_t value = first; value < first + count; ++value) {
        const auto root = static_cast<std::int32_t>(math::sqrt(static_cast<T>(value)));
        if (value < 0 ? root != -1 : root < 0 || root * root > value || (root + 1) * (root + 1) <= value) {
            return false;
        }
    }
    return true;
}

/**
 * @brief One chunk of 64 values checked by checkSqrtRange.
 * @details A variable per chunk keeps each within the constant evaluation limits of the compilers.
 */
template <typename T, std::size_t I>
constexpr bool sqrtChunkOk = checkSqrtRange<T>(static_cast<std::int32_t>(I) * 64, 64);

/**
 * @brief Combines the chunks in a constant expression.
 * @details Uses an array, since Apple Clang limits fold expressions to 256 operands.
 * @return true if every chunk is right
 */
template <typename T, std::size_t... I> constexpr bool checkSqrtExhaustively(std::index_sequence<I...>) {
    bool ok = true;
    for (bool chunk : {sqrtChunkOk<T, I>...}) {
        ok = ok && chunk;
    }
    return ok;
}

} // namespace

TEMPLATE_LIST_TEST_CASE("integer traits", "[integer_types]", testtypes::All) {
    using T = TestType;
    STATIC_REQUIRE(math::Integer<T>);
    STATIC_REQUIRE(math::Integer<const T>);
    STATIC_REQUIRE(math::isSignedInteger<T> == (static_cast<T>(-1) < static_cast<T>(0)));
    STATIC_REQUIRE(bool(math::maxInteger<T> > make<T>(0)));
    STATIC_REQUIRE(magnitudeBits<T>() >= 7);
    STATIC_REQUIRE(math::HasPlus<T>);
    STATIC_REQUIRE(math::HasMinus<T>);
    STATIC_REQUIRE(math::HasMultiplies<T>);
    STATIC_REQUIRE(math::HasDivides<T>);
    STATIC_REQUIRE(math::HasModulus<T>);
    STATIC_REQUIRE(math::HasNegation<T>);
    STATIC_REQUIRE(math::HasLess<T>);
    STATIC_REQUIRE(math::HasLessEqual<T>);
    STATIC_REQUIRE(math::HasGreater<T>);
    STATIC_REQUIRE(math::HasGreaterEqual<T>);
    STATIC_REQUIRE(math::HasMathSqrt<T>);
}

TEMPLATE_LIST_TEST_CASE("sqrt of integer types", "[integer_types]", testtypes::All) {
    STATIC_REQUIRE(checkSqrt<TestType>());
    CHECK(checkSqrt<TestType>());
    if constexpr (sizeof(TestType) <= 2) {
        const auto values = std::int32_t{1} << (8 * sizeof(TestType));
        CHECK(checkSqrtRange<TestType>(0, values));
        STATIC_REQUIRE(
            checkSqrtExhaustively<TestType>(std::make_index_sequence<(1u << (8 * sizeof(TestType))) / 64>()));
    }
}

static_assert(!math::Integer<bool>);
static_assert(!math::Integer<const bool>);
static_assert(!math::Integer<float>);
static_assert(!math::Integer<double>);
static_assert(!math::Integer<int*>);
static_assert(!math::Integer<int&>);
