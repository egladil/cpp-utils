#include "javawrap_collection.h"
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <utility>
#include <vector>

void initJVM();

using jwrap::operator""_class;

using JString = decltype("java.lang.String"_class)::type;

namespace {
JString makeString(const std::string_view& value) {
    return JString(jwrap::Object(value));
}
} // namespace

TEST_CASE("List add, get and iterate", "[JWrap]") {
    initJVM();

    auto list = jwrap::makeArrayList<JString>();
    REQUIRE(list.empty());

    REQUIRE(list.add(makeString("a")));
    list.push_back(makeString("b"));
    REQUIRE(list.size() == 2);
    REQUIRE(list.get(1).toString() == "b");

    std::vector<std::string> values;
    for (const auto& value : list) {
        values.push_back(value.toString());
    }
    REQUIRE(values == std::vector<std::string>{"a", "b"});

    list.add(1, makeString("c"));
    REQUIRE(list.set(2, makeString("d")).toString() == "b");
    REQUIRE(list.get(1).toString() == "c");
    REQUIRE(list.get(2).toString() == "d");

    list.resize(1);
    REQUIRE(list.size() == 1);

    list.clear();
    REQUIRE(list.begin() == list.end());
}

TEST_CASE("Collection assignment", "[JWrap]") {
    initJVM();

    auto set = jwrap::makeHashSet<JString>();
    set.add(makeString("a"));

    auto other = jwrap::makeHashSet<JString>();
    other = std::as_const(set);
    REQUIRE(other == set);
    REQUIRE(other.size() == 1);
}
