#include "enum_iterator.h"
#include "enum_limits.h"
#include "enum_map.h"
#include "enum_optional.h"
#include "enum_set.h"

#include <optional>
#include <type_traits>

namespace {

/** @brief An enum for the conversion checks. */
enum class Color {
    /** @brief The only value. */
    Red,
};

/** @brief A second enum, unrelated to Color. */
enum class Fruit {
    /** @brief The only value. */
    Apple,
};

/** @brief A type that converts to Color only explicitly. */
struct ExplicitColor {
    /**
     * @brief Declared only, for checking convertibility.
     * @return a Color
     */
    explicit operator Color() const;
};

} // namespace

/** @brief Gives Color its one-value range. */
template <> struct enums::EnumLimits<Color> {
    /** @brief Lowest value. */
    static constexpr std::intmax_t first = 0;
    /** @brief One past the only value. */
    static constexpr std::intmax_t end = 1;
};

/** @brief Gives Fruit its one-value range. */
template <> struct enums::EnumLimits<Fruit> {
    /** @brief Lowest value. */
    static constexpr std::intmax_t first = 0;
    /** @brief One past the only value. */
    static constexpr std::intmax_t end = 1;
};

namespace {

using OptionalColor = enums::EnumOptional<Color>;
using OptionalFruit = enums::EnumOptional<Fruit>;

static_assert(!std::is_convertible_v<int, OptionalColor>);
static_assert(!std::is_convertible_v<Fruit, OptionalColor>);
static_assert(!std::is_convertible_v<OptionalFruit, OptionalColor>);
static_assert(!std::is_convertible_v<std::optional<Fruit>, OptionalColor>);
static_assert(!std::is_convertible_v<ExplicitColor, OptionalColor>);
static_assert(std::is_constructible_v<OptionalColor, ExplicitColor>);
static_assert(std::is_convertible_v<Color, OptionalColor>);
static_assert(std::is_convertible_v<std::optional<Color>, OptionalColor>);

} // namespace
