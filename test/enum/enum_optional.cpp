#include "enum_optional.h"
#include "test_enums.h"

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

using enums::EnumOptional;

namespace {

using Opt = EnumOptional<Color>;

/**
 * @brief Maps an integer to an optional colour, in a constant expression.
 * @param value The integer
 * @return Red for 0, Green for 1, otherwise empty
 */
constexpr Opt toColor(int value) {
    switch (value) {
    case 0: return Color::Red;
    case 1: return Color::Green;
    default: break;
    }
    return {};
}

} // namespace

TEST_CASE("EnumOptional works in constant expressions", "[enum]") {
    STATIC_REQUIRE(toColor(0).has_value());
    STATIC_REQUIRE(*toColor(1) == Color::Green);
    STATIC_REQUIRE_FALSE(toColor(7).has_value());
    STATIC_REQUIRE(toColor(7).value_or(Color::Blue) == Color::Blue);
}

TEST_CASE("EnumOptional is empty or holds a value", "[enum]") {
    Opt empty;
    CHECK_FALSE(empty);
    CHECK_FALSE(empty.has_value());
    CHECK_FALSE(Opt(std::nullopt).has_value());
    CHECK_THROWS_AS(empty.value(), std::bad_optional_access);
    CHECK_THROWS_AS(std::as_const(empty).value(), std::bad_optional_access);
    CHECK_THROWS_AS(std::move(empty).value(), std::bad_optional_access);
    CHECK(static_cast<int>(*empty) == -1);
    CHECK(empty.value_or(Color::Blue) == Color::Blue);
    CHECK(Opt().value_or(Color::Blue) == Color::Blue);

    Opt red = Color::Red;
    CHECK(red);
    CHECK(red.value() == Color::Red);
    CHECK(std::as_const(red).value() == Color::Red);
    CHECK(Opt(Color::Red).value() == Color::Red);
    CHECK(*red == Color::Red);
    CHECK(red.value_or(Color::Blue) == Color::Red);
    CHECK(Opt(std::in_place, Color::Green) == Color::Green);

    red.value() = Color::Blue;
    CHECK(*red == Color::Blue);
    *red = Color::Green;
    CHECK(*red == Color::Green);
    red.reset();
    CHECK_FALSE(red);
    CHECK(red.emplace(Color::Yellow) == Color::Yellow);
    red = std::nullopt;
    CHECK_FALSE(red);
    red = Color::Red;
    CHECK(*red == Color::Red);
}

TEST_CASE("EnumOptional converts to and from std::optional", "[enum]") {
    std::optional<Color> standard = Color::Blue;
    Opt fromStandard = standard;
    CHECK(fromStandard == Color::Blue);
    std::optional<Color> back = fromStandard;
    CHECK(back == Color::Blue);
    CHECK(Opt().to_optional() == std::nullopt);
    CHECK(fromStandard.to_optional() == std::optional(Color::Blue));
    if (std::optional<Color> converted = toColor(1)) {
        CHECK(*converted == Color::Green);
    } else {
        FAIL("no value");
    }
    if (std::optional<Color> converted = toColor(9)) {
        FAIL("unexpected value");
    }

    Opt moved = std::move(standard);
    CHECK(moved == Color::Blue);
    CHECK_FALSE(standard.has_value());

    std::optional<Color> source = Color::Red;
    moved = source;
    CHECK(moved == Color::Red);
    moved = std::move(source);
    CHECK_FALSE(source.has_value());
    moved = std::optional<Color>();
    CHECK_FALSE(moved);
}

TEST_CASE("EnumOptional copies and moves between identical types keep the source", "[enum]") {
    Opt source = Color::Red;
    Opt copy = source;
    Opt moved = std::move(source);
    CHECK(copy == moved);
    CHECK(source.has_value());
}

TEST_CASE("EnumOptional monadic operations", "[enum]") {
    Opt red = Color::Red;
    const Opt empty;
    auto next = [](Color color) { return Opt(static_cast<Color>(static_cast<int>(color) + 1)); };
    auto number = [](Color color) { return static_cast<int>(color) + 10; };

    CHECK(red.and_then(next) == Color::Green);
    CHECK(std::as_const(red).and_then(next) == Color::Green);
    CHECK(Opt(red).and_then(next) == Color::Green);
    CHECK_FALSE(empty.and_then(next));
    CHECK(red.transform(number) == 10);
    CHECK(std::as_const(red).transform(number) == 10);
    CHECK(Opt(red).transform(number) == 10);
    CHECK(empty.transform(number) == std::nullopt);

    auto blue = [] { return Opt(Color::Blue); };
    CHECK(red.or_else(blue) == Color::Red);
    CHECK(empty.or_else(blue) == Color::Blue);
    CHECK(Opt().or_else(blue) == Color::Blue);
}

TEST_CASE("EnumOptional compares, swaps and hashes", "[enum]") {
    const Opt empty;
    const Opt red = Color::Red;
    const Opt blue = Color::Blue;
    CHECK(empty == Opt());
    CHECK(empty != red);
    CHECK(red < blue);
    CHECK(empty < red);
    CHECK(empty == std::nullopt);
    CHECK(red != std::nullopt);
    CHECK(red > std::nullopt);
    CHECK(red == Color::Red);
    CHECK(Color::Red == red);
    CHECK(red != Color::Blue);
    CHECK(red < Color::Blue);
    CHECK(empty < Color::Red);
    CHECK(empty != static_cast<Color>(-1));

    Opt a = red;
    Opt b;
    a.swap(b);
    CHECK_FALSE(a);
    CHECK(b == red);
    swap(a, b);
    CHECK(a == red);

    CHECK(std::hash<Opt>{}(red) == std::hash<Opt>{}(Opt(Color::Red)));
    CHECK(std::hash<Opt>{}(empty) == std::hash<Opt>{}(Opt()));
}

TEST_CASE("makeEnumOptional", "[enum]") {
    CHECK(enums::makeEnumOptional(Color::Blue) == Color::Blue);
    CHECK(enums::makeEnumOptional<Color>(Color::Green) == Color::Green);
    CHECK(enums::makeEnumOptional<Color>() == Color::Red);
    static_assert(enums::isEnumOptionalV<const Opt&>);
    static_assert(!enums::isEnumOptionalV<std::optional<Color>>);
}

namespace {

/** @brief An enum unrelated to Color. */
enum class Other {
    /** @brief Value 0. */
    X,
    /** @brief Value 1. */
    Y
};

using RedIsEmpty = EnumOptional<Color, Color::Red>;

/** @brief A type that converts to Color only explicitly. */
struct ExplicitColor {
    /**
     * @brief Converts to Color.
     * @return Blue
     */
    explicit operator Color() const { return Color::Blue; }
};

} // namespace

static_assert(!std::is_convertible_v<int, Opt>);
static_assert(!std::is_convertible_v<Other, Opt>);
static_assert(!std::is_convertible_v<ExplicitColor, Opt>);
static_assert(std::is_constructible_v<Opt, ExplicitColor>);
static_assert(std::is_convertible_v<Color, Opt>);
static_assert(std::is_convertible_v<std::optional<Color>, Opt>);
static_assert(std::is_convertible_v<RedIsEmpty, Opt>);
static_assert(sizeof(Opt) == sizeof(Color));

TEST_CASE("EnumOptional with its own invalid value compares, swaps and hashes", "[enum]") {
    const RedIsEmpty empty;
    const RedIsEmpty green = Color::Green;
    const RedIsEmpty blue = Color::Blue;
    CHECK(empty == RedIsEmpty(Color::Red));
    CHECK(empty != green);
    CHECK(green < blue);
    CHECK(empty < green);
    CHECK(empty == std::nullopt);
    CHECK(green > std::nullopt);
    CHECK(green == Color::Green);
    CHECK(empty != Color::Red);
    CHECK(green < Color::Blue);

    RedIsEmpty a = green;
    RedIsEmpty b;
    swap(a, b);
    CHECK_FALSE(a);
    CHECK(b == green);

    CHECK(std::hash<RedIsEmpty>{}(green) == std::hash<RedIsEmpty>{}(RedIsEmpty(Color::Green)));
    CHECK(std::hash<RedIsEmpty>{}(empty) == std::hash<RedIsEmpty>{}(RedIsEmpty()));
}

TEST_CASE("EnumOptional converts between invalid values", "[enum]") {
    const Opt red = Color::Red;
    CHECK_FALSE(RedIsEmpty(red).has_value());
    CHECK_FALSE(Opt(RedIsEmpty()).has_value());
    CHECK(Opt(RedIsEmpty(Color::Blue)) == Color::Blue);
    CHECK(red != RedIsEmpty());
    CHECK(Opt() == RedIsEmpty());
    CHECK(Opt(Color::Green) == RedIsEmpty(Color::Green));
    CHECK(Opt() < RedIsEmpty(Color::Green));

    RedIsEmpty source = Color::Blue;
    Opt target = std::move(source);
    CHECK(target == Color::Blue);
    CHECK_FALSE(source);
    source = Color::Green;
    target = std::move(source);
    CHECK_FALSE(source);
    target = RedIsEmpty();
    CHECK_FALSE(target);
    const RedIsEmpty yellow = Color::Yellow;
    target = yellow;
    CHECK(target == Color::Yellow);
    CHECK(yellow.has_value());
}

TEST_CASE("Storing the invalid value by any route empties the optional", "[enum]") {
    Opt opt = Color::Red;
    *opt = static_cast<Color>(-1);
    CHECK_FALSE(opt);
    opt.emplace(static_cast<Color>(-1));
    CHECK_FALSE(opt);
    CHECK_FALSE(RedIsEmpty(Color::Red).has_value());
    CHECK(*RedIsEmpty() == Color::Red);
}

TEST_CASE("EnumOptional compares with std::optional", "[enum]") {
    const Opt red = Color::Red;
    CHECK(red == std::optional(Color::Red));
    CHECK(std::optional(Color::Red) == red);
    CHECK(red != std::optional(Color::Blue));
    CHECK(red != std::optional<Color>());
    CHECK(Opt() == std::optional<Color>());
    CHECK(Opt() < std::optional(Color::Red));
    CHECK(red < std::optional(Color::Blue));
    CHECK(red > std::optional<Color>());
}

TEST_CASE("Explicit conversions construct", "[enum]") {
    CHECK(Opt(ExplicitColor()) == Color::Blue);
}

TEST_CASE("The default invalid value follows the limits", "[enum]") {
    CHECK(static_cast<int>(*EnumOptional<Color>()) == -1);
    CHECK(static_cast<int>(*EnumOptional<Signed>()) == -4);
    CHECK(static_cast<int>(*EnumOptional<Sparse>()) == 0);
    CHECK(static_cast<int>(*EnumOptional<Wide>()) == 255);
    CHECK(static_cast<int>(*EnumOptional<Empty>()) == -1);
    CHECK_FALSE(EnumOptional<Full, Full{255}>().has_value());
}

namespace {

/** @brief A class with implicit conversions from and to Color, and explicit ones to other types. */
struct ColorWrapper {
    /** @brief The colour as an integer. */
    int value;

    /**
     * @brief Wraps a colour.
     * @param color The colour
     */
    constexpr ColorWrapper(Color color) : value(static_cast<int>(color)) {}
    /**
     * @brief Converts to the wrapped colour.
     * @return the colour
     */
    constexpr operator Color() const { return static_cast<Color>(value); }
    /**
     * @brief Converts to the integer.
     * @return value
     */
    explicit constexpr operator int() const { return value; }
    /**
     * @brief Converts explicitly to any other type.
     * @return value converted to T
     */
    template <typename T> explicit constexpr operator T() const { return static_cast<T>(value); }
};

/** @brief An unscoped enum. */
enum Unscoped : int {
    /** @brief Value 0. */
    UnscopedA,
    /** @brief Value 1. */
    UnscopedB
};

/** @brief A class whose conversion to Color throws. */
struct Throwing {
    /**
     * @brief Always throws std::runtime_error.
     * @return nothing; std::runtime_error is thrown
     */
    operator Color() const { throw std::runtime_error("no color"); }
};

/** @brief An enum with a comparison that may throw. */
enum class Loud {
    /** @brief The only value. */
    A
};

/**
 * @brief A comparison of Loud that is not noexcept and always gives true.
 * @return true
 */
[[maybe_unused]] bool operator==(Loud, Loud) noexcept(false) {
    return true;
}

} // namespace

TEST_ENUM_LIMITS(Unscoped, 0, 2);
TEST_ENUM_LIMITS(Loud, 0, 1);

TEST_CASE("EnumOptional compares with values that convert to its enum", "[enum]") {
    const Opt green = Color::Green;
    const ColorWrapper field(Color::Green);
    CHECK(green == field);
    CHECK(field == green);
    CHECK_FALSE(green != field);
    CHECK_FALSE(Opt() == field);
    STATIC_REQUIRE(Opt(Color::Green) == ColorWrapper(Color::Green));

    const EnumOptional<Unscoped> b = UnscopedB;
    CHECK(b == 1);
    CHECK(1 == b);
    CHECK(b != 0);
    CHECK(b > 0);
    CHECK_FALSE(EnumOptional<Unscoped>() == 0);

    CHECK(green == std::optional<Color>(Color::Green));
    CHECK(Opt() == std::optional<Color>());
    CHECK(green > std::optional<Color>());
}

TEST_CASE("EnumOptional::and_then lets a generic callable change the value", "[enum]") {
    Opt green = Color::Green;
    const Opt result = green.and_then([](auto& color) {
        color = Color::Blue;
        return Opt(color);
    });
    CHECK(result == Color::Blue);
    CHECK(green == Color::Blue);
}

TEST_CASE("EnumOptional::emplace converts like a cast", "[enum]") {
    Opt opt;
    CHECK(opt.emplace(0) == Color::Red);
    CHECK(opt.emplace(ColorWrapper(Color::Blue)) == Color::Blue);
}

TEST_CASE("EnumOptional is noexcept only where its conversions are", "[enum]") {
    STATIC_REQUIRE_FALSE(std::is_nothrow_constructible_v<Opt, Throwing>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_assignable_v<Opt&, Throwing>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_constructible_v<Opt, std::in_place_t, Throwing>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_constructible_v<Opt, const std::optional<Throwing>&>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_constructible_v<Opt, std::optional<Throwing>&&>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_assignable_v<Opt&, const std::optional<Throwing>&>);
    STATIC_REQUIRE_FALSE(std::is_nothrow_assignable_v<Opt&, std::optional<Throwing>&&>);
    STATIC_REQUIRE_FALSE(noexcept(std::declval<Opt&>().emplace(Throwing{})));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const Opt&>().value_or(Throwing{})));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<Opt&&>().value_or(Throwing{})));
    STATIC_REQUIRE_FALSE(noexcept(enums::makeEnumOptional<Color>(Throwing{})));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const Opt&>() == Throwing{}));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const EnumOptional<Loud>&>() == EnumOptional<Loud>()));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const EnumOptional<Loud>&>() == std::optional<Loud>()));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const EnumOptional<Loud>&>() == Loud::A));

    STATIC_REQUIRE(std::is_nothrow_constructible_v<Opt, Color>);
    STATIC_REQUIRE(std::is_nothrow_assignable_v<Opt&, Color>);
    STATIC_REQUIRE(std::is_nothrow_constructible_v<Opt, std::optional<Color>>);
    STATIC_REQUIRE(std::is_nothrow_constructible_v<Opt, RedIsEmpty>);
    STATIC_REQUIRE(noexcept(std::declval<Opt&>().emplace(Color::Red)));
    STATIC_REQUIRE(noexcept(std::declval<Opt&>().value_or(Color::Red)));
    STATIC_REQUIRE(noexcept(std::declval<Opt&>() == Color::Red));
    STATIC_REQUIRE(noexcept(std::declval<Opt&>() == Opt()));
    STATIC_REQUIRE(noexcept(std::declval<Opt&>() < Opt()));
    STATIC_REQUIRE(noexcept(swap(std::declval<Opt&>(), std::declval<Opt&>())));

    CHECK_THROWS_AS(Opt(Throwing{}), std::runtime_error);
    Opt opt;
    CHECK_THROWS_AS(opt = Throwing{}, std::runtime_error);
    CHECK_THROWS_AS(opt.emplace(Throwing{}), std::runtime_error);
    CHECK_THROWS_AS(opt.value_or(Throwing{}), std::runtime_error);
}

namespace {

/**
 * @brief Assigns each supported kind of source to one optional and checks the result.
 * @return true if every assignment left the expected state
 */
constexpr bool assignsFromEveryForm() {
    Opt opt = Color::Green;
    opt = {};
    bool ok = !opt.has_value();

    opt = {Color::Blue};
    ok = ok && opt == Color::Blue;
    Color yellow = Color::Yellow;
    opt = yellow;
    ok = ok && opt == Color::Yellow;
    opt = ColorWrapper(Color::Green);
    ok = ok && opt == Color::Green;
    opt = std::nullopt;
    ok = ok && !opt.has_value();
    opt = std::optional<Color>(Color::Blue);
    ok = ok && opt == Color::Blue;
    opt = std::optional<Color>();
    ok = ok && !opt.has_value();
    opt = RedIsEmpty(Color::Green);
    ok = ok && opt == Color::Green;
    opt = Opt(Color::Yellow);
    ok = ok && opt == Color::Yellow;

    RedIsEmpty own = Color::Green;
    own = {};
    return ok && !own.has_value();
}

} // namespace

TEST_CASE("EnumOptional assigned from empty braces is empty", "[enum]") {
    STATIC_REQUIRE(assignsFromEveryForm());
    CHECK(assignsFromEveryForm());
}
