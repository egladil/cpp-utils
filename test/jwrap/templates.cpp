#include "javawrap.h"
#include "javawrap_array.h"
#include <catch2/catch_test_macros.hpp>

#include <stdint.h>
#include <string>
#include <utility>

void initJVM();

using jwrap::operator""_class;

using JInteger = decltype("java.lang.Integer"_class)::type;
using JMath = decltype("java.lang.Math"_class)::type;
using JString = decltype("java.lang.String"_class)::type;

TEST_CASE("Static members of a TypedObject", "[JWrap]") {
    initJVM();

    REQUIRE(JInteger::getStatic<int32_t>("MAX_VALUE") == INT32_MAX);
    REQUIRE(JMath::invokeStatic<int32_t, int32_t, int32_t>("max", 3, 7) == 7);
}

TEST_CASE("Instance members by name and by id", "[JWrap]") {
    initJVM();

    auto clazz = jwrap::Class::forName("java/io/ByteArrayOutputStream");
    jwrap::Object stream = clazz.newInstance();
    stream.invoke<void, int32_t>("write", 'a');

    REQUIRE(stream.get<int32_t>("count") == 1);
    REQUIRE(stream.invoke<std::string>("toString") == "a");

    stream.set<int32_t>("count", 0);
    REQUIRE(stream.invoke<std::string>("toString").empty());

    auto count = clazz.getField<int32_t>("count");
    (stream->*count) = 1;
    REQUIRE(static_cast<int32_t>(stream->*count) == 1);
}

TEST_CASE("java_cast", "[JWrap]") {
    initJVM();

    jwrap::Object string(std::string_view("text"));

    auto sequence = jwrap::java_cast<decltype("java.lang.CharSequence"_class)>(string);
    REQUIRE(sequence == string);
    REQUIRE_THROWS_AS(jwrap::java_cast<JInteger::classId>(string), jwrap::CastException);
}

TEST_CASE("TypedArray elements", "[JWrap]") {
    initJVM();

    const int32_t data[] = {1, 2, 3};
    jwrap::TypedArray<int32_t> array(data);

    REQUIRE(array.size() == 3);
    REQUIRE(static_cast<int32_t>(array[1]) == 2);

    array[1] = 20;
    REQUIRE(static_cast<int32_t>(array[1]) == 20);

    array.fill(5);
    REQUIRE(static_cast<int32_t>(array[0]) == 5);
    REQUIRE(static_cast<int32_t>(array[2]) == 5);
}

TEST_CASE("TypedArray range-for", "[JWrap]") {
    initJVM();

    jwrap::TypedArray<int32_t> array({1, 2, 3});

    int32_t sum = 0;
    for (int32_t value : array) {
        sum += value;
    }
    REQUIRE(sum == 6);

    sum = 0;
    for (int32_t value : std::as_const(array)) {
        sum += value;
    }
    REQUIRE(sum == 6);
}

TEST_CASE("Object array fill", "[JWrap]") {
    initJVM();

    jwrap::TypedArray<JString> array(size_t(2));
    array.fill(JString(jwrap::Object(std::string_view("a"))));

    REQUIRE(static_cast<JString>(array[0]).toString() == "a");
    REQUIRE(static_cast<JString>(array[1]).toString() == "a");
}
