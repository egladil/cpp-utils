#include "vector.h"
#include "distance.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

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

/** @brief Holds a Vector with a braced default member initialiser. */
struct Defaults {
    /** @brief The initialised vector. */
    Vector<std::uint32_t, 2> size = {800, 600};
};

/** @brief A plain 2D point, converted to and from Vector. */
struct Point {
    /** @brief Horizontal coordinate. */
    float x;
    /** @brief Vertical coordinate. */
    float y;
};

/**
 * @brief Converts a Point to a vector.
 * @param value The point
 * @return the vector
 */
constexpr V2f toVector(const Point& value) {
    return {value.x, value.y};
}

/**
 * @brief Converts a vector to a Point.
 * @param value The vector
 * @return the point
 */
constexpr Point toPoint(const V2f& value) {
    return {value.x(), value.y()};
}

/** @brief std::span deduces a fixed extent from T. */
template <typename T>
concept NotDynamic = requires(T v) {
    { std::span(v) };
} && decltype(std::span(std::declval<T>()))::extent != std::dynamic_extent;

/** @brief std::span can be deduced from T. */
template <typename T>
concept SpanDeducible = requires { std::span(std::declval<T>()); };

/**
 * @brief Takes a span of fixed extent.
 * @param values Three numbers
 * @return their sum
 */
float sumFixed(std::span<const float, 3> values) {
    return values[0] + values[1] + values[2];
}

/**
 * @brief Takes a span of dynamic extent.
 * @param values The numbers
 * @return how many there are
 */
std::size_t countDynamic(std::span<const float> values) {
    return values.size();
}

/**
 * @brief A type that can be assigned from int but not converted from it.
 */
struct AssignOnly {
    /** @brief The stored int. */
    int value = 0;

    /**
     * @brief Stores an int.
     * @param v The value
     * @return this
     */
    AssignOnly& operator=(int v) {
        value = v;
        return *this;
    }
};

/** @brief V can be brace-initialised from Args. */
template <typename V, typename... Args>
concept BraceConstructible = requires(Args... args) { V{args...}; };

/** @brief Converts implicitly to double. */
struct Convertible {
    /**
     * @brief Converts to double.
     * @return 1.0
     */
    constexpr operator double() const { return 1.0; }
};

/** @brief Converts to double only explicitly. */
struct ExplicitlyConvertible {
    /**
     * @brief Converts to double.
     * @return 1.0
     */
    explicit constexpr operator double() const { return 1.0; }
};

/** @brief Converts implicitly to int and explicitly to double, with different results. */
struct ImplicitAndExplicit {
    /**
     * @brief The implicit conversion.
     * @return 2
     */
    constexpr operator int() const { return 2; }
    /**
     * @brief The explicit conversion.
     * @return 3.0
     */
    explicit constexpr operator double() const { return 3.0; }
};

/** @brief Bit-fields, which cannot be bound to forwarding references. */
struct Bits {
    /** @brief A signed 5-bit field. */
    int x : 5;
    /** @brief An unsigned 3-bit field. */
    unsigned y : 3;
};

#pragma pack(push, 1)
/** @brief A packed struct with misaligned members. */
struct Packed {
    /** @brief Puts the following members off their alignment. */
    char tag;
    /** @brief A misaligned 16-bit member. */
    std::int16_t x;
    /** @brief A misaligned 32-bit member. */
    std::int32_t y;
};
#pragma pack(pop)

/** @brief Holds a static constant without an out-of-class definition. */
struct Constants {
    /** @brief A constant that must not be odr-used. */
    static const int value = 3;
};

} // namespace

static_assert(sizeof(V3f) == sizeof(float[3]));
static_assert(alignof(V3f) == alignof(float));
static_assert(std::ranges::contiguous_range<V3f>);
static_assert(std::ranges::sized_range<V3f>);
static_assert(std::is_trivially_copyable_v<V3f>);
static_assert(std::is_same_v<V3f::value_type, float>);
static_assert(std::is_same_v<V3f::iterator, std::array<float, 3>::iterator>);

static_assert(!std::is_constructible_v<V2, std::vector<std::string>>);
static_assert(!std::is_constructible_v<V2, const std::vector<std::string>&>);
static_assert(std::is_constructible_v<V2, std::vector<int>>);
static_assert(std::is_constructible_v<V2, std::vector<double>&>);
static_assert(std::is_constructible_v<Vector<AssignOnly, 2>, const std::array<int, 2>&>);
static_assert(!std::is_convertible_v<double, V2>);
static_assert(!std::is_convertible_v<std::vector<double>, V2>);
static_assert(std::tuple_size_v<V3> == 3);
static_assert(std::is_same_v<std::tuple_element_t<2, V3>, double>);

TEST_CASE("Vector construction forms", "[vector]") {
    CHECK(same(V3f(), {0, 0, 0}));
    CHECK(same(V3f{}, {0, 0, 0}));
    CHECK(same(V3f{1, 2, 3}, {1, 2, 3}));
    const V3f copyList = {1, 2, 3};
    CHECK(same(copyList, {1, 2, 3}));
    CHECK(same(V3f(2), {2, 2, 2}));
    CHECK(same(V3i(7), {7, 7, 7}));
    CHECK(same(Defaults{}.size, {800u, 600u}));

    const std::array<float, 3> array = {4, 5, 6};
    CHECK(same(V3f(array), {4, 5, 6}));
    float raw[3] = {4, 5, 6};
    CHECK(same(V3f(raw), {4, 5, 6}));
    CHECK(same(V3f(std::span(raw, 3)), {4, 5, 6}));
    CHECK(same(V3f(std::span<const float>(raw, 2)), {4, 5, 0}));
    std::vector<float> longer = {1, 2, 3, 4, 5};
    CHECK(same(V3f(longer), {1, 2, 3}));
    CHECK(same(V4f(V2f{1, 2}), {1, 2, 0, 0}));
    CHECK(same(V2f(V4f{1, 2, 3, 4}), {1, 2}));
    CHECK(same(V2f(V2i{3, 4}), {3, 4}));
    CHECK(same(V3i(std::views::iota(1, 4)), {1, 2, 3}));

    V3f original = {1, 2, 3};
    V3f copy(original);
    V3f braced{original};
    V3f moved = std::move(original);
    CHECK(same(copy, {1, 2, 3}));
    CHECK(same(braced, {1, 2, 3}));
    CHECK(same(moved, {1, 2, 3}));
    copy = {9, 8, 7};
    CHECK(same(copy, {9, 8, 7}));
    copy = braced;
    CHECK(same(copy, {1, 2, 3}));
    const std::array<V2f, 2> vertices = {{{-1, 2}, {3, 4}}};
    CHECK(same(vertices[0], {-1, 2}));

    CHECK(same(toVector(Point{1, 2}), {1, 2}));
    CHECK(toPoint(V2f{1, 2}).y == 2);
}

TEST_CASE("Vector is constructed from scalars in parentheses", "[vector]") {
    std::int16_t x = 3;
    const std::int16_t y = -4;
    CHECK(V2(x, y) == V2{3.0, -4.0});
    CHECK(V3(x, 2.5f, true) == V3{3.0, 2.5, 1.0});
    STATIC_REQUIRE(V2(1, 2) == V2{1.0, 2.0});
    STATIC_REQUIRE(Vector<int, 2>(1.75, -1.75) == Vector<int, 2>{1, -1});
    enum Plain { Seven = 7 };
    CHECK(V2(Seven, 'a') == V2{7.0, 97.0});
    CHECK(std::vector<V2>{V2(0, 0)}.emplace_back(x, y) == V2{3.0, -4.0});

    STATIC_REQUIRE_FALSE(BraceConstructible<V2, std::int16_t, std::int16_t>);
    STATIC_REQUIRE_FALSE(BraceConstructible<Vector<int, 2>, double, double>);
    STATIC_REQUIRE(BraceConstructible<V2, double, float>);

    STATIC_REQUIRE_FALSE(std::is_convertible_v<int, V2>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V2, int, int, int>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V3, int, int>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Vector<int, 1>, int, int>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V2, const double*, const double*>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V2, std::string, std::string>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V2, ExplicitlyConvertible, ExplicitlyConvertible>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<V2, Convertible, std::string>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Vector<V2, 2>, Convertible, Convertible>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Vector<std::string, 2>, Convertible, Convertible>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Vector<std::string, 2>, int, int>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Vector<V2, 2>, int, int>);
}

TEST_CASE("Vector takes bit-fields, packed fields and undefined constants in parentheses", "[vector]") {
    const Bits bits = {-3, 5};
    CHECK(V2(bits.x, bits.y) == V2{-3.0, 5.0});
    Packed packed = {0, 7, 8};
    CHECK(V2(packed.x, packed.y) == V2{7.0, 8.0});
    CHECK(Vector<int, 2>(Constants::value, Constants::value) == Vector<int, 2>{3, 3});
}

TEST_CASE("Vector of scalars takes classes that convert implicitly in parentheses", "[vector]") {
    STATIC_REQUIRE(V2(Convertible{}, 2) == V2{1.0, 2.0});
    STATIC_REQUIRE(Vector<int, 2>(Convertible{}, Convertible{}) == Vector<int, 2>{1, 1});
    STATIC_REQUIRE(V2(ImplicitAndExplicit{}, ImplicitAndExplicit{}) == V2{2.0, 2.0});
    const std::atomic<double> first = 1.5;
    std::atomic<int> second = 2;
    CHECK(V2(first, second) == V2{1.5, 2.0});
}

TEST_CASE("Vector construction from ranges and vectors is unchanged", "[vector]") {
    const std::array<int, 3> source = {1, 2, 3};
    CHECK(V3i(source) == V3i{1, 2, 3});
    CHECK(V3i(std::span(source)) == V3i{1, 2, 3});
    CHECK(V2(source) == V2{1.0, 2.0});
    CHECK(V3i(V3i{4, 5, 6}) == V3i{4, 5, 6});
    CHECK(V3i(7) == V3i{7, 7, 7});

    const Vector<V2, 2> nested = {V2(1, 2), V2{3, 4}};
    CHECK(nested[1] == V2{3, 4});
    const Vector<V2, 2> braced = {{1, 2}, {3, 4}};
    CHECK(braced == nested);

    const Vector<std::string, 2> strings = {"a", "b"};
    CHECK(strings[1] == "b");
    const Vector<std::string, 2> filled(std::string("c"));
    CHECK(filled.size() == 2);
}

TEST_CASE("Vector accepts ranges whose elements can only be assigned", "[vector]") {
    const Vector<AssignOnly, 2> v(std::array<int, 2>{1, 2});
    CHECK(v[1].value == 2);
}

TEST_CASE("Vector moves from rvalue ranges only", "[vector]") {
    std::vector<std::string> source = {std::string(100, 'a'), std::string(100, 'b')};
    const Vector<std::string, 2> copied(source);
    CHECK(source[0].size() == 100);
    const Vector<std::string, 2> moved(std::move(source));
    CHECK(moved[0].size() == 100);
    CHECK(source[0].empty());
}

TEST_CASE("Vector does not move out of a temporary view", "[vector]") {
    const std::string first(100, 'a');
    const std::string second(100, 'b');
    std::vector<std::string> source = {first, second};

    const Vector<std::string, 1> taken(source | std::views::take(1));
    CHECK(taken[0] == first);
    const Vector<std::string, 2> spanned{std::span<std::string>(source)};
    CHECK(spanned[1] == second);
    const Vector<std::string, 2> subrange(std::ranges::subrange(source.begin(), source.end()));
    CHECK(subrange[1] == second);

    CHECK(source == std::vector<std::string>{first, second});
}

TEST_CASE("Vector element access", "[vector]") {
    V4f v = {1, 2, 3, 4};
    const V4f& c = v;
    CHECK(v.x() + v.y() + v.z() + v.w() == 10);
    CHECK(c.x() + c.y() + c.z() + c.w() == 10);
    v.x() = 5;
    v.w() = 8;
    CHECK(v[0] == 5);
    CHECK(c[3] == 8);
    v[1] = 6;
    CHECK(v.at(1) == 6);
    CHECK(c.at(1) == 6);
    CHECK_THROWS_AS(v.at(4), std::out_of_range);
    CHECK(v.front() == 5);
    CHECK(c.back() == 8);
    CHECK(v.data()[2] == 3);
    CHECK(c.data() == &c[0]);
    CHECK(v.size() == 4);
    CHECK(v.max_size() == 4);
    CHECK_FALSE(v.empty());
    CHECK(*v.begin() == 5);
    CHECK(*c.begin() == 5);
    CHECK(*v.cbegin() == 5);
    CHECK(*v.rbegin() == 8);
    CHECK(*c.rbegin() == 8);
    CHECK(*v.crbegin() == 8);
    CHECK(v.end() - v.begin() == 4);
    CHECK(c.end() - c.begin() == 4);
    CHECK(v.cend() - v.cbegin() == 4);
    CHECK(v.rend() - v.rbegin() == 4);
    CHECK(c.rend() - c.rbegin() == 4);
    CHECK(v.crend() - v.crbegin() == 4);

    v.fill(2);
    CHECK(same(v, {2, 2, 2, 2}));
    V4f other = {1, 2, 3, 4};
    v.swap(other);
    CHECK(same(v, {1, 2, 3, 4}));
    CHECK(same(other, {2, 2, 2, 2}));
}

TEST_CASE("Vector unary plus and structured bindings", "[vector]") {
    const V3 v = {1, 2, 3};
    CHECK(+v == v);
    const auto& [x, y, z] = v;
    CHECK(x + y + z == 6);
    V2 mutableVector = {1, 2};
    auto& [a, b] = mutableVector;
    a = 5;
    CHECK(mutableVector.x() == 5);
    CHECK(b == 2);
    CHECK(math::get<1>(V2{3, 4}) == 4);
    CHECK(math::distanceXySquared(V2{0, 0}, V2{3, 4}) == 25);
    CHECK(math::distanceXy(V2f{0, 0}, std::array{3, 4}) == 5);
}

TEST_CASE("asVector aliases the first elements", "[vector]") {
    V4f v = {1, 2, 3, 4};
    V2f& head = v.asVector<2>();
    CHECK(&head[0] == &v[0]);
    head = {7, 8};
    CHECK(same(v, {7, 8, 3, 4}));
    v[1] = 9;
    CHECK(head.y() == 9);
    const V4f& c = v;
    const V3f& three = c.asVector<3>();
    CHECK(three.z() == 3);
    v.asVector<4>() += 1.0f;
    CHECK(same(v, {8, 10, 4, 5}));
}

TEST_CASE("std::span of a Vector has a fixed extent", "[vector]") {
    V3f v = {1, 2, 3};
    const V3f& c = v;
    static_assert(std::is_same_v<decltype(std::span(v)), std::span<float, 3>>);
    static_assert(std::is_same_v<decltype(std::span(c)), std::span<const float, 3>>);
    static_assert(decltype(std::as_bytes(std::span(v)))::extent == 3 * sizeof(float));
    static_assert(decltype(std::as_writable_bytes(std::span(v)))::extent == 3 * sizeof(float));
    static_assert(NotDynamic<V3f&>);
    static_assert(NotDynamic<const V3f&>);
    CHECK(std::span(v).data() == v.data());
    CHECK(std::span(c)[2] == 3);
    const std::span<float> dynamic = v;
    CHECK(dynamic.size() == 3);
}

TEST_CASE("std::span deduction in every form", "[vector]") {
    V3f v = {1, 2, 3};
    const V3f& c = v;

    std::span braced{v};
    std::span constBraced{c};
    static_assert(std::is_same_v<decltype(braced), std::span<float, 3>>);
    static_assert(std::is_same_v<decltype(constBraced), std::span<const float, 3>>);
    CHECK(braced.data() == v.data());
    CHECK(constBraced.data() == v.data());

    // The fixed-extent conversion is explicit, so neither copy-initialisation nor a fixed parameter accepts a Vector.
    static_assert(!std::is_convertible_v<V3f&, std::span<float, 3>>);
    static_assert(!std::is_convertible_v<V3f&, std::span<const float, 3>>);
    static_assert(std::is_constructible_v<std::span<float, 3>, V3f&>);
    static_assert(std::is_convertible_v<V3f&, std::span<float>>);

    static_assert(!SpanDeducible<V3f>);
    static_assert(std::is_same_v<decltype(std::span(std::declval<const V3f>())), std::span<const float>>);

    CHECK(sumFixed(std::span(v)) == 6);
    CHECK(sumFixed(std::span<const float, 3>(c)) == 6);
    CHECK(countDynamic(v) == 3);
    CHECK(countDynamic(c) == 3);
    CHECK(countDynamic(V3f{1, 2, 3}) == 3);
}

TEST_CASE("Vector round-trips through std::span", "[vector]") {
    V3f v = {1, 2, 3};
    const V3f& c = v;
    CHECK(same(V3f{std::span(v)}, {1, 2, 3}));
    CHECK(same(V3f{std::span(c)}, {1, 2, 3}));
    CHECK(same(V3f{std::span<const float>(c)}, {1, 2, 3}));
    CHECK(same(V2f{std::span(v)}, {1, 2}));
    CHECK(same(V4f{std::span(c)}, {1, 2, 3, 0}));

    const V3f copy{std::span(v)};
    v[0] = 10;
    CHECK(copy.x() == 1);
    const std::span view{v};
    view[1] = 20;
    CHECK(same(V3f{std::span(v)}, {10, 20, 3}));
}
