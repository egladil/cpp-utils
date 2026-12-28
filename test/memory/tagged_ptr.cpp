#include "tagged_ptr.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Tag and pointer", "[TaggedPtr]") {
    int value = 17;
    memory::TaggedPtr<int> pointer(&value, 5);

    REQUIRE(pointer.get() == &value);
    REQUIRE(pointer.tag() == 5);
    REQUIRE(*pointer == 17);
}
