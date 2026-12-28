#include "tagged_ptr.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Tag and pointer", "[TaggedPtr]") {
    int value = 17;
    memory::TaggedPtr<int> pointer(&value, 5);

    REQUIRE(pointer.get() == &value);
    REQUIRE(pointer.tag() == 5);
    REQUIRE(*pointer == 17);
}

TEST_CASE("Ordering against nullptr", "[TaggedPtr]") {
    int value = 17;
    const memory::TaggedPtr<int> pointer(&value, 5);
    const memory::TaggedPtr<int> null(nullptr, 5);

    REQUIRE((pointer <=> nullptr) == std::weak_ordering::greater);
    REQUIRE((nullptr <=> pointer) == std::weak_ordering::less);
    REQUIRE((null <=> nullptr) == std::weak_ordering::equivalent);
    REQUIRE((nullptr <=> null) == std::weak_ordering::equivalent);
}
