#include "private_tag.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <type_traits>

namespace {

/** @brief A class constructible only with its own tag. */
class Guarded {
  public:
    /** @brief Requires a tag, which only Guarded can create. */
    explicit Guarded(util::PrivateTag<Guarded>) {}

    /**
     * @brief Creates an instance through make_shared.
     * @return the instance
     */
    static std::shared_ptr<Guarded> create() { return std::make_shared<Guarded>(util::PrivateTag<Guarded>()); }
};

} // namespace

static_assert(!std::is_default_constructible_v<util::PrivateTag<Guarded>>);
static_assert(std::is_copy_constructible_v<util::PrivateTag<Guarded>>);

TEST_CASE("Only T can create its PrivateTag", "[util]") {
    CHECK(Guarded::create() != nullptr);
}
