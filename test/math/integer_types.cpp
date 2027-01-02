#include "integer_types.h"
#include "concepts.h"
#include "distance.h"
#include "functions.h"
#include "integer.h"
#include "vector.h"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>

// Catch2 cannot print all of these types, so every comparison is made to bool inside the checks.

namespace {

using math::ipow;
using math::Vector;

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

/**
 * @brief Checks math::ipow at edge cases, powers of 3 and negative exponents.
 * @return true if all results are right
 */
template <typename T> constexpr bool checkIpow() {
    const T zero = make<T>(0);
    const T one = make<T>(1);
    const T two = make<T>(2);
    const T largest = math::maxInteger<T>;
    const int bits = magnitudeBits<T>();

    bool ok = ipow(zero, zero) == one && ipow(zero, make<T>(5)) == zero && ipow(one, largest) == one;
    ok = ok && ipow(largest, zero) == one && ipow(largest, one) == largest && ipow(lowest<T>(), one) == lowest<T>();
    ok = ok && ipow(two, make<T>(bits - 1)) == static_cast<T>(one << (bits - 1));

    T power = one;
    int exponent = 0;
    while (power <= static_cast<T>(largest / make<T>(3))) {
        power = static_cast<T>(power * make<T>(3));
        ++exponent;
        ok = ok && ipow(make<T>(3), make<T>(exponent)) == power;
    }

    if constexpr (math::isSignedInteger<T>) {
        const T minusOne = make<T>(-1);
        ok = ok && ipow(make<T>(-2), make<T>(bits)) == lowest<T>();
        ok = ok && ipow(make<T>(-3), make<T>(3)) == make<T>(-27);
        ok = ok && ipow(minusOne, largest) == minusOne;
        ok = ok && ipow(one, minusOne) == one && ipow(one, lowest<T>()) == one;
        ok = ok && ipow(minusOne, minusOne) == minusOne && ipow(minusOne, make<T>(-2)) == one;
        ok = ok && ipow(minusOne, lowest<T>()) == one;
        ok = ok && ipow(two, minusOne) == zero && ipow(largest, lowest<T>()) == zero;
        ok = ok && ipow(lowest<T>(), minusOne) == zero;
    }
    return ok;
}

/**
 * @brief Checks math::ipow for every base of an 8-bit type.
 * @details Every exponent whose result the type can hold, and every negative exponent.
 * @return true if all results are right
 */
template <typename T> bool checkIpowExhaustively() {
    const auto first = static_cast<std::int64_t>(lowest<T>());
    const auto last = static_cast<std::int64_t>(math::maxInteger<T>);
    for (std::int64_t base = first; base <= last; ++base) {
        std::int64_t expected = 1;
        for (std::int64_t exponent = 0; exponent <= last && expected >= first && expected <= last; ++exponent) {
            if (!(ipow(static_cast<T>(base), static_cast<T>(exponent)) == static_cast<T>(expected))) {
                return false;
            }
            expected *= base;
        }
        for (std::int64_t exponent = -1; exponent >= first; --exponent) {
            if (base == 0) {
                break;
            }
            const std::int64_t value = base == 1 ? 1 : base == -1 ? (exponent % 2 == 0 ? 1 : -1) : 0;
            if (!(ipow(static_cast<T>(base), static_cast<T>(exponent)) == static_cast<T>(value))) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Checks the element operators of Vector for every pair of 8-bit values.
 * @details Skips results the type cannot hold; unsigned results wrap.
 * @return true if all results are right
 */
template <typename T> bool checkVectorOperatorsExhaustively() {
    const int first = static_cast<int>(lowest<T>());
    const int last = static_cast<int>(math::maxInteger<T>);
    const auto fits = [&](int value) { return !math::isSignedInteger<T> || (value >= first && value <= last); };
    for (int a = first; a <= last; ++a) {
        for (int b = first; b <= last; ++b) {
            const Vector<T, 1> x(static_cast<T>(a));
            const Vector<T, 1> y(static_cast<T>(b));
            bool ok = (x == y) == (a == b) && x.min(y)[0] == static_cast<T>(a < b ? a : b) &&
                      x.max(y)[0] == static_cast<T>(a > b ? a : b);
            ok = ok && (!fits(a + b) || (x + y)[0] == static_cast<T>(a + b));
            ok = ok && (!fits(a - b) || (x - y)[0] == static_cast<T>(a - b));
            ok = ok && (!fits(a * b) || (x * y)[0] == static_cast<T>(a * b));
            if (b != 0 && fits(a / b)) {
                ok = ok && (x / y)[0] == static_cast<T>(a / b) && (x % y)[0] == static_cast<T>(a % b);
            }
            if (!ok) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Creates a 3D vector from ints.
 * @param x First element
 * @param y Second element
 * @param z Third element
 * @return the vector
 */
template <typename T> constexpr Vector<T, 3> vec(int x, int y, int z) {
    return {make<T>(x), make<T>(y), make<T>(z)};
}

/**
 * @brief Checks construction, arithmetic, products, conversions and span use of Vector<T, 3>.
 * @return true if all checks pass
 */
template <typename T> constexpr bool checkVector() {
    using V = Vector<T, 3>;
    const V a = vec<T>(12, 8, 6);
    const V b = vec<T>(3, 2, 1);
    const T two = make<T>(2);

    bool ok = V() == vec<T>(0, 0, 0) && V(two) == vec<T>(2, 2, 2) && V(a) == a && a != b;
    ok = ok && a + b == vec<T>(15, 10, 7) && a - b == vec<T>(9, 6, 5) && a * b == vec<T>(36, 16, 6);
    ok = ok && a / b == vec<T>(4, 4, 6) && a % vec<T>(5, 3, 4) == vec<T>(2, 2, 2);
    ok = ok && a + two == vec<T>(14, 10, 8) && two + a == vec<T>(14, 10, 8);
    ok = ok && a - two == vec<T>(10, 6, 4) && make<T>(20) - a == vec<T>(8, 12, 14);
    ok = ok && a * two == vec<T>(24, 16, 12) && two * a == vec<T>(24, 16, 12);
    ok = ok && a / two == vec<T>(6, 4, 3) && make<T>(24) / a == vec<T>(2, 3, 4);
    ok = ok && a % make<T>(5) == vec<T>(2, 3, 1) && make<T>(25) % a == vec<T>(1, 1, 1);
    ok = ok && +a == a && -a == vec<T>(-12, -8, -6);

    V c = a;
    c += b;
    c -= b;
    c *= b;
    c /= b;
    ok = ok && c == a;
    c += two;
    c -= two;
    c *= two;
    c /= two;
    ok = ok && c == a;
    c %= vec<T>(5, 3, 4);
    ok = ok && c == vec<T>(2, 2, 2);
    c %= two;
    ok = ok && c == V();

    const V d = vec<T>(2, 4, 6);
    ok = ok && d.sum() == make<T>(12) && d.prod() == make<T>(48) && d.dot(b) == make<T>(20);
    ok = ok && d.cross(b) == vec<T>(-8, 16, -8);
    ok = ok && vec<T>(2, 3, 6).lengthSquared() == make<T>(49) && vec<T>(2, 3, 6).length() == make<T>(7);
    ok = ok && vec<T>(1, 2, 3).length() == make<T>(3);
    ok = ok && a.min(vec<T>(5, 9, 6)) == vec<T>(5, 8, 6) && a.max(vec<T>(5, 9, 6)) == vec<T>(12, 9, 6);

    ok = ok && a.template staticCast<std::int64_t>() == vec<std::int64_t>(12, 8, 6);
    ok = ok && a.template staticCast<std::uint8_t>() == vec<std::uint8_t>(12, 8, 6);
    ok = ok && vec<std::int64_t>(12, 8, 6).template staticCast<T>() == a;
#ifdef CPPUTILS_INT128
    ok = ok && a.template staticCast<int128_t>().template staticCast<T>() == a;
#endif
    const V top(math::maxInteger<T>);
    const V bottom(lowest<T>());
    ok = ok && top.max(bottom) == top && top.min(bottom) == bottom;

    const std::span view{a};
    static_assert(decltype(view)::extent == 3);
    ok = ok && view[1] == make<T>(8) && V(view) == a;
    return ok;
}

/**
 * @brief Checks that writing through asVector changes the original.
 * @return true if the write is seen
 */
template <typename T> bool checkAsVector() {
    Vector<T, 3> a = vec<T>(1, 2, 3);
    auto& head = a.template asVector<2>();
    head[1] = make<T>(9);
    return a == vec<T>(1, 9, 3) && head.sum() == make<T>(10);
}

/**
 * @brief Checks the numeric_limits of Vector<T, 2>.
 * @return true if right, or if T has no numeric_limits
 */
template <typename T> constexpr bool checkNumericLimits() {
    if constexpr (std::numeric_limits<T>::is_specialized) {
        using Limits = std::numeric_limits<Vector<T, 2>>;
        return (Limits::max)() == Vector<T, 2>(math::maxInteger<T>) && (Limits::min)() == Vector<T, 2>(lowest<T>()) &&
               Limits::lowest() == Vector<T, 2>(lowest<T>());
    } else {
        return true;
    }
}

/**
 * @brief Checks the distance functions, also at the extreme values of T.
 * @return true if all results are right
 */
template <typename T> constexpr bool checkDistance() {
    const Vector<T, 2> a{make<T>(1), make<T>(2)};
    const Vector<T, 2> b{make<T>(4), make<T>(6)};
    const std::array<T, 2> c{make<T>(4), make<T>(6)};
    const std::array<T, 2> far{math::maxInteger<T>, make<T>(0)};
    const std::array<T, 2> low{lowest<T>(), make<T>(0)};
    const std::array<T, 2> origin{make<T>(0), make<T>(0)};

    // 2^bits, which the largest value rounds to when it has more bits than a double holds.
    const int bits = magnitudeBits<T>();
    double limit = 1.0;
    for (int i = 0; i < bits; ++i) {
        limit *= 2.0;
    }
    const double largest = bits > 53 ? limit : limit - 1.0;
    const double smallest = math::isSignedInteger<T> ? -limit : 0.0;

    return math::distanceXySquared(a, b) == 25.0 && math::distanceXy(a, c) == 5.0 &&
           math::invDistanceXySquared(b, a) == 1.0 / 25.0 && math::invDistanceXy(b, a) == 1.0 / 5.0 &&
           math::distanceXySquared(far, origin) == largest * largest &&
           math::distanceXySquared(low, origin) == smallest * smallest;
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
    STATIC_REQUIRE(math::HasSum<Vector<T, 3>>);
    STATIC_REQUIRE(math::HasDotProduct<Vector<T, 3>>);
    STATIC_REQUIRE(math::HasCrossProduct<Vector<T, 3>>);
    STATIC_REQUIRE(math::HasLength<Vector<T, 3>>);
    STATIC_REQUIRE(math::HasNormalized<Vector<T, 3>>);
    STATIC_REQUIRE(sizeof(Vector<T, 3>) == 3 * sizeof(T));
    STATIC_REQUIRE(alignof(Vector<T, 3>) == alignof(T));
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

TEMPLATE_LIST_TEST_CASE("ipow of integer types", "[integer_types]", testtypes::All) {
    STATIC_REQUIRE(checkIpow<TestType>());
    CHECK(checkIpow<TestType>());
    if constexpr (sizeof(TestType) == 1) {
        CHECK(checkIpowExhaustively<TestType>());
    }
}

TEMPLATE_LIST_TEST_CASE("Vector of integer types", "[integer_types]", testtypes::All) {
    STATIC_REQUIRE(checkVector<TestType>());
    CHECK(checkVector<TestType>());
    CHECK(checkAsVector<TestType>());
    STATIC_REQUIRE(checkNumericLimits<TestType>());
    CHECK(bool(vec<TestType>(1, 2, 3).at(2) == make<TestType>(3)));
    if constexpr (sizeof(TestType) == 1) {
        CHECK(checkVectorOperatorsExhaustively<TestType>());
    }
}

TEMPLATE_LIST_TEST_CASE("distance between points of integer types", "[integer_types]", testtypes::All) {
    STATIC_REQUIRE(checkDistance<TestType>());
    CHECK(checkDistance<TestType>());
}

static_assert(!math::Integer<bool>);
static_assert(!math::Integer<const bool>);
static_assert(!math::Integer<float>);
static_assert(!math::Integer<double>);
static_assert(!math::Integer<int*>);
static_assert(!math::Integer<int&>);

namespace {

/**
 * @brief Whether T is promoted to int, so a product that overflows T is still defined.
 * @return true if T is promoted
 */
template <typename T> constexpr bool isPromoted() {
    // libc++ counts _BitInt as std::integral, though it is never promoted.
    return sizeof(T) < sizeof(int) && std::is_same_v<decltype(+T{}), int>;
}

/**
 * @brief Checks every way Vector multiplies, with the largest values that are defined.
 * @return true if all products are right
 */
template <typename T> constexpr bool checkLargestProducts() {
    const T top = math::maxInteger<T>;
    const T zero = make<T>(0);
    const T one = make<T>(1);
    const Vector<T, 2> pair(top);
    const Vector<T, 3> triple(top);
    bool ok = true;

    const auto isFilledWith = [](const auto& vector, T value) {
        for (const T& element : vector) {
            if (!(element == value)) {
                return false;
            }
        }
        return true;
    };

    if constexpr (!math::isSignedInteger<T> || isPromoted<T>()) {
        // The largest value is 2^n - 1 or 2^(n - 1) - 1, whose square is 1 modulo 2^n.
        ok = ok && isFilledWith(pair * pair, one);
        ok = ok && isFilledWith(pair * top, one);
        ok = ok && isFilledWith(top * pair, one);
        Vector<T, 2> inPlace = pair;
        inPlace *= pair;
        ok = ok && isFilledWith(inPlace, one);
        inPlace = pair;
        inPlace *= top;
        ok = ok && isFilledWith(inPlace, one);
        ok = ok && pair.prod() == one;
        ok = ok && triple.dot(triple) == make<T>(3);
        ok = ok && triple.lengthSquared() == make<T>(3);
        ok = ok && isFilledWith(triple.cross(triple), zero);
        ok = ok && ipow(top, make<T>(2)) == one;
    } else {
        const Vector<T, 2> ones(one);
        ok = ok && isFilledWith(pair * ones, top);
        ok = ok && isFilledWith(ones * top, top);
        ok = ok && isFilledWith(pair * make<T>(-1), static_cast<T>(-top));
        ok = ok && ones.prod() == one;
    }

    if constexpr (!math::isSignedInteger<T> || isPromoted<T>()) {
        const T twice = static_cast<T>(-2 + 0);
        ok = ok && isFilledWith(pair + pair, twice);
        ok = ok && pair.sum() == twice;
        ok = ok && isFilledWith(pair - pair, zero);
        ok = ok && isFilledWith(-pair, static_cast<T>(zero - top));
        ok = ok && isFilledWith(+pair, top);
    }
    return ok;
}

} // namespace

TEMPLATE_LIST_TEST_CASE("Vector multiplies the largest values of integer types", "[integer_types]", testtypes::All) {
    STATIC_REQUIRE(checkLargestProducts<TestType>());
    CHECK(checkLargestProducts<TestType>());
}
