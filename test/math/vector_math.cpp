#include "vector.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numbers>
#include <span>
#include <vector>

using Catch::Approx;
using math::ElementOrder2d;
using math::ElementOrder3d;
using math::Vector;

namespace {

using V2 = Vector<double, 2>;
using V3 = Vector<double, 3>;
using V2f = Vector<float, 2>;
using V3f = Vector<float, 3>;
using V4f = Vector<float, 4>;
using V2i = Vector<int, 2>;
using V3i = Vector<int, 3>;

/**
 * @brief Compares a vector with an array element by element.
 * @param vector The vector
 * @param expected The array
 * @return true if all elements are equal
 */
template <typename T, std::size_t N> bool same(const Vector<T, N>& vector, const std::array<T, N>& expected) {
    return std::ranges::equal(vector, expected);
}

/** @brief V has a callable prod(). */
template <typename V>
concept HasProd = requires(V v) { v.prod(); };

} // namespace

TEST_CASE("Vector arithmetic", "[vector]") {
    const V2f a = {8, 6};
    const V2f b = {2, 3};
    CHECK(same(a + b, {10, 9}));
    CHECK(same(a - b, {6, 3}));
    CHECK(same(a * b, {16, 18}));
    CHECK(same(a / b, {4, 2}));
    CHECK(same(a + 1.0f, {9, 7}));
    CHECK(same(1.0f + a, {9, 7}));
    CHECK(same(a - 1.0f, {7, 5}));
    CHECK(same(10.0f - a, {2, 4}));
    CHECK(same(a * 2.0f, {16, 12}));
    CHECK(same(2.0f * a, {16, 12}));
    CHECK(same(a / 2.0f, {4, 3}));
    CHECK(same(24.0f / a, {3, 4}));
    CHECK(same(-a, {-8, -6}));
    CHECK(same(V2i{7, 9} % V2i{4, 5}, {3, 4}));
    CHECK(same(V2i{7, 9} % 4, {3, 1}));
    CHECK(same(20 % V2i{7, 9}, {6, 2}));

    // Scalars of another type convert to the element type.
    CHECK(same(a * 2, {16, 12}));
    CHECK(same(a / std::size_t{2}, {4, 3}));
    CHECK(same(a + 0.5, {8.5f, 6.5f}));
    CHECK(same(V3i(1) - V3i{1, 2, 3}, {0, -1, -2}));

    V2f v = a;
    v += b;
    CHECK(same(v, {10, 9}));
    v -= b;
    CHECK(same(v, {8, 6}));
    v /= b;
    CHECK(same(v, {4, 2}));
    v += 1.0f;
    CHECK(same(v, {5, 3}));
    v -= 1.0f;
    CHECK(same(v, {4, 2}));
    v /= 2.0f;
    CHECK(same(v, {2, 1}));
    v += {1, 1};
    CHECK(same(v, {3, 2}));
    (v += b) += b;
    CHECK(same(v, {7, 8}));

    V2i i = {7, 9};
    i %= V2i{4, 5};
    CHECK(same(i, {3, 4}));
    i %= 2;
    CHECK(same(i, {1, 0}));

    std::vector<V2f> points = {a, b};
    V2f wrapped = a;
    CHECK(same(std::ref(wrapped) + b, {10, 9}));
    CHECK(same(b + std::ref(wrapped), {10, 9}));
    CHECK(same(std::plus<>()(points[0], points[1]), {10, 9}));
}

TEST_CASE("Vector products and lengths", "[vector]") {
    const V3f v = {1, 2, 2};
    CHECK(v.sum() == 5);
    CHECK(v.prod() == 4);
    CHECK(v.dot(V3f{4, 5, 6}) == 26);
    CHECK(same(V3f{1, 0, 0}.cross(V3f{0, 1, 0}), {0, 0, 1}));
    CHECK(same(V3f{1, 2, 3}.cross(V3f{4, 5, 6}), {-3, 6, -3}));
    CHECK(v.lengthSquared() == 9);
    CHECK(v.length() == Approx(3));
    CHECK(v.normalized().x() == Approx(1.0 / 3));
    CHECK(v.normalized().length() == Approx(1));
    CHECK((V3f{1, 2, 3} / std::size_t{2}).sum() == 3);
}

TEST_CASE("Vector conversions and transforms", "[vector]") {
    V4f v = {1, 2, 3, 4};
    CHECK(same(v.toVector<2>(), {1, 2}));
    CHECK(same(V2f{1, 2}.toVector<3>(), {1, 2, 0}));
    CHECK(same(v.transform([](float f) { return static_cast<int>(f) * 2; }), std::array<int, 4>{2, 4, 6, 8}));
    CHECK(same(v.staticCast<int>(), std::array<int, 4>{1, 2, 3, 4}));
    const Vector<std::uint32_t, 2> size = Vector<int, 2>{640, 480}.staticCast<std::uint32_t>();
    CHECK(same(size, {640u, 480u}));

    int value = 0;
    const Vector<int*, 2> pointers = {&value, &value};
    CHECK(pointers.reinterpretCast<std::uintptr_t>()[0] == reinterpret_cast<std::uintptr_t>(&value));

    V2f a = {1, 2};
    a.apply([](float f) { return f + 1; });
    CHECK(same(a, {2, 3}));
    a.apply(V2f{3, 4}, std::multiplies<>());
    CHECK(same(a, {6, 12}));
    CHECK(same(a.applyToCopy(std::negate<>()), {-6, -12}));
    CHECK(same(a.applyToCopy(V2f{1, 1}, std::plus<>()), {7, 13}));
    CHECK(same(a, {6, 12}));

    std::size_t order[3] = {2, 0, 1};
    std::array<std::size_t, 3> arrayOrder = {1, 1, 0};
    V3f r = {4, 5, 6};
    CHECK(same(r.rearrange(std::span<std::size_t, 3>(order)), {6, 4, 5}));
    CHECK(same(r.rearrange(arrayOrder), {5, 5, 4}));
}

TEST_CASE("Vector satisfies the math concepts", "[vector]") {
    static_assert(math::HasPlus<V3f> && math::HasMinus<V3f> && math::HasMultiplies<V3f> && math::HasDivides<V3f>);
    static_assert(math::HasNegation<V3f>);
    static_assert(math::HasSum<V3f> && math::HasDotProduct<V3f> && math::HasCrossProduct<V3f>);
    static_assert(math::HasLength<V3f> && math::HasLengthSquared<V3f> && math::HasNormalized<V3f>);
    static_assert(!math::HasCrossProduct<V2f>);
}

TEST_CASE("Vector works in constant expressions", "[vector]") {
    STATIC_REQUIRE(V3f{1, 2, 3}.sum() == 6);
    STATIC_REQUIRE((V3f{1, 2, 3} * 2.0f)[2] == 6);
    STATIC_REQUIRE(V3i{1, 2, 3}.dot(V3i{4, 5, 6}) == 32);
    STATIC_REQUIRE(V3f{1, 0, 0}.cross(V3f{0, 1, 0}).z() == 1);
    STATIC_REQUIRE(V3f(V2f{1, 2}).y() == 2);
}

#if defined(__cpp_if_consteval)
TEST_CASE("Vector length works in constant expressions", "[vector]") {
    STATIC_REQUIRE(V3f{1, 2, 2}.length() == 3);
    STATIC_REQUIRE(V3f{3, 0, 0}.normalized().x() == 1);
}
#endif

TEST_CASE("Vector compares exactly", "[vector]") {
    CHECK(V2{1, 2} == V2{1, 2});
    CHECK(V2{1, 2} != V2{1, 3});
    STATIC_REQUIRE(V3i{1, 2, 3} == V3i{1, 2, 3});
}

TEST_CASE("Vector multiplies in place", "[vector]") {
    V2 v = {2, 3};
    v *= V2{4, 5};
    CHECK(v == V2{8, 15});
    v *= 2.0;
    CHECK(v == V2{16, 30});
}

TEST_CASE("Integral Vector length rounds down", "[vector]") {
    CHECK(Vector<int, 2>{3, 4}.length() == 5);
    CHECK(Vector<int, 2>{1, 1}.length() == 1);
}

TEST_CASE("Vector rearranges by named order", "[vector]") {
    const Vector<int, 2> two = {10, 20};
    CHECK(two.rearrange(ElementOrder2d::Xx) == Vector<int, 2>{10, 10});
    CHECK(two.rearrange(ElementOrder2d::Xy) == Vector<int, 2>{10, 20});
    CHECK(two.rearrange(ElementOrder2d::Yx) == Vector<int, 2>{20, 10});
    CHECK(two.rearrange(ElementOrder2d::Yy) == Vector<int, 2>{20, 20});

    V3i three = {1, 2, 3};
    for (int order = 0; order < 27; ++order) {
        const V3i expected = {order / 9 + 1, order / 3 % 3 + 1, order % 3 + 1};
        CHECK(three.rearrange(static_cast<ElementOrder3d>(order)) == expected);
    }
    CHECK(three.rearrange(ElementOrder3d::Yzx) * three.rearrange(ElementOrder3d::Zxy) == V3i{6, 3, 2});
    CHECK(three.rearrange({2, 2, 0}) == V3i{3, 3, 1});
    STATIC_REQUIRE(V3i{1, 2, 3}.rearrange(ElementOrder3d::Zyx) == V3i{3, 2, 1});
}

TEST_CASE("Vector rounding and extremes", "[vector]") {
    const V3 v = {-1.5, 0.4, 2.5};
    CHECK(v.floor() == V3{-2, 0, 2});
    CHECK(v.ceil() == V3{-1, 1, 3});
    CHECK(v.round() == V3{-2, 0, 3});
    const V3 other = {0, -1, 5};
    CHECK((v.min)(other) == V3{-1.5, -1, 2.5});
    CHECK((v.max)(other) == V3{0, 0.4, 5});
    STATIC_REQUIRE((V3i{1, 5, 3}.min)(V3i{4, 2, 3}) == V3i{1, 2, 3});
}

TEST_CASE("Vector atan is atan2(y, x)", "[vector]") {
    CHECK(V2{1, 0}.atan() == 0);
    CHECK(V2{0, 1}.atan() == Approx(std::numbers::pi / 2));
    CHECK(V2{-1, 0}.atan() == Approx(std::numbers::pi));
    CHECK(V2{1, 1}.atan() == Approx(std::numbers::pi / 4));
}

TEST_CASE("Vector cross product", "[vector]") {
    CHECK(V3{0, 0, 1}.cross(V3{1, 0, 0}) == V3{0, 1, 0});
    CHECK(V3{1, 2, 3}.cross(V3{4, 5, 6}) == V3{-3, 6, -3});
}

TEST_CASE("closestPointOnLine clamps to the segment", "[vector]") {
    const V2 a = {0, 0};
    const V2 b = {10, 0};
    CHECK(math::closestPointOnLine(V2{4, 3}, a, b) == V2{4, 0});
    CHECK(math::closestPointOnLine(V2{-4, 3}, a, b) == a);
    CHECK(math::closestPointOnLine(V2{14, 3}, a, b) == b);
    CHECK(math::closestPointOnLine(V2{4, 3}, a, a) == a);
    CHECK(math::closestPointOnLine(V2{4, 3}, a, V2{1e-5, 0}) == a);
    const V3 near = math::closestPointOnLine(V3{1, 0, 0}, V3{0, 0, 0}, V3{2, 2, 0});
    CHECK(near.x() == Approx(0.5));
    CHECK(near.y() == Approx(0.5));
}

TEST_CASE("isInsideCircle rounds the distance", "[vector]") {
    const V2 center = {0, 0};
    CHECK(math::isInsideCircle(V2{3, 4}, center, 5));
    CHECK(math::isInsideCircle(V2{5.4, 0}, center, 5));
    CHECK_FALSE(math::isInsideCircle(V2{5.5, 0}, center, 5));
    CHECK(math::isInsideCircle(V3{0, 0, 2}, V3{0, 0, 0}, 2));
    CHECK_FALSE(math::isInsideCircle(V3{2, 2, 2}, V3{0, 0, 0}, 2));
}

TEST_CASE("numeric_limits of a Vector holds the element limits", "[vector]") {
    using Limits = std::numeric_limits<V2>;
    using Element = std::numeric_limits<double>;
    static_assert(Limits::is_specialized);
    static_assert(Limits::digits == Element::digits && Limits::digits10 == Element::digits10);
    static_assert(Limits::max_digits10 == Element::max_digits10 && Limits::radix == Element::radix);
    static_assert(Limits::is_signed && !Limits::is_integer && !Limits::is_exact && Limits::has_infinity);
    static_assert(Limits::min_exponent == Element::min_exponent && Limits::max_exponent10 == Element::max_exponent10);
    STATIC_REQUIRE((Limits::min)() == V2(Element::min()));
    STATIC_REQUIRE((Limits::max)() == V2(Element::max()));
    STATIC_REQUIRE(Limits::lowest() == V2(Element::lowest()));
    STATIC_REQUIRE(Limits::epsilon() == V2(Element::epsilon()));
    STATIC_REQUIRE(Limits::round_error() == V2(Element::round_error()));
    STATIC_REQUIRE(Limits::denorm_min() == V2(Element::denorm_min()));
    STATIC_REQUIRE(Limits::infinity() == V2(Element::infinity()));
    CHECK(std::isnan(Limits::quiet_NaN().x()));
    CHECK(std::isnan(Limits::signaling_NaN().y()));
    STATIC_REQUIRE((std::numeric_limits<V3i>::max)() == V3i((std::numeric_limits<int>::max)()));
}

TEST_CASE("Vector length of narrow integers does not overflow in the squares", "[vector]") {
    STATIC_REQUIRE(Vector<std::int8_t, 2>{12, 0}.length() == 12);
    STATIC_REQUIRE(Vector<std::int8_t, 2>{12, 0}.normalized() == Vector<std::int8_t, 2>{1, 0});
    CHECK(Vector<std::int8_t, 2>{12, 0}.length() == 12);
    CHECK(Vector<std::int8_t, 2>{0, -100}.length() == 100);
    CHECK(Vector<std::uint8_t, 2>{16, 0}.length() == 16);
    CHECK(Vector<std::uint8_t, 2>{16, 0}.normalized() == Vector<std::uint8_t, 2>{1, 0});
    CHECK(Vector<std::int16_t, 2>{200, 0}.length() == 200);
    CHECK(Vector<std::uint16_t, 1>{65535}.length() == 65535);
    CHECK(Vector<std::int32_t, 2>{50000, 0}.length() == 50000);
    CHECK(Vector<std::int32_t, 2>{30000, 40000}.length() == 50000);
    CHECK(Vector<std::int32_t, 1>{std::numeric_limits<std::int32_t>::max()}.length() ==
          std::numeric_limits<std::int32_t>::max());
    STATIC_REQUIRE(Vector<std::uint32_t, 2>{4000000000u, 0}.length() == 4000000000u);
    STATIC_REQUIRE(std::is_same_v<decltype(Vector<std::int8_t, 2>{}.length()), std::int8_t>);
}

TEST_CASE("Vector without elements has no sum or product", "[vector]") {
    using None = Vector<int, 0>;
    STATIC_REQUIRE_FALSE(math::HasSum<None>);
    STATIC_REQUIRE_FALSE(HasProd<None>);
    STATIC_REQUIRE_FALSE(math::HasDotProduct<None>);
    STATIC_REQUIRE_FALSE(math::HasLengthSquared<None>);
    STATIC_REQUIRE_FALSE(math::HasLength<None>);
    STATIC_REQUIRE_FALSE(math::HasNormalized<None>);
    STATIC_REQUIRE(math::HasSum<Vector<int, 1>>);
    STATIC_REQUIRE(HasProd<Vector<int, 1>>);
}
