#include "javawrap.h"
#include <catch2/catch_test_macros.hpp>

#include <stdint.h>

void initJVM();

using jwrap::operator""_class;

namespace {
template <typename TBox, typename T> T unbox(const std::string_view& method, T value) {
    auto box = TBox::template invokeStatic<TBox, T>("valueOf", value);
    return box.template invoke<T>(method);
}
} // namespace

TEST_CASE("Instance methods returning primitives", "[JWrap]") {
    initJVM();

    REQUIRE(unbox<decltype("java.lang.Byte"_class)::type>("byteValue", uint8_t(200)) == 200);
    REQUIRE(unbox<decltype("java.lang.Character"_class)::type>("charValue", uint16_t(40000)) == 40000);
    REQUIRE(unbox<decltype("java.lang.Short"_class)::type>("shortValue", int16_t(-20000)) == -20000);
    REQUIRE(unbox<decltype("java.lang.Integer"_class)::type>("intValue", int32_t(-100000)) == -100000);
    REQUIRE(unbox<decltype("java.lang.Long"_class)::type>("longValue", int64_t(1) << 40) == int64_t(1) << 40);
    REQUIRE(unbox<decltype("java.lang.Float"_class)::type>("floatValue", 1.5f) == 1.5f);
    REQUIRE(unbox<decltype("java.lang.Double"_class)::type>("doubleValue", 2.5) == 2.5);
}
