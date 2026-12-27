#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "sqwrap.h"

namespace {

bool run(sqwrap::Vm& vm, std::string_view source) {
    fmt::memory_buffer buf;
    buf.append(source);
    return vm.execute(buf, "test");
}

template <typename T> T get(sqwrap::Vm& vm, const std::string_view& name) {
    std::optional<T> value = vm.getRootTable().get<T>(name);
    REQUIRE(value.has_value());
    return *value;
}

struct Message {
    sqwrap::LogLevel level;
    std::string text;
};
std::vector<Message> messages;

void collect(sqwrap::LogLevel level, const sqwrap::SourceLocation&, std::string_view message) {
    messages.push_back({level, std::string(message)});
}

struct LogCapture {
    LogCapture() {
        messages.clear();
        sqwrap::Vm::setLogCallback(&collect);
    }
    ~LogCapture() { sqwrap::Vm::setLogCallback(nullptr); }

    std::string all() const {
        std::string result;
        for (const Message& message : messages) {
            result += message.text;
        }
        return result;
    }
};

struct Counter {
    using SqwrapClass = void;

    static inline int alive = 0;
    int64_t value = 0;

    Counter() { ++alive; }
    explicit Counter(int64_t value) : value(value) { ++alive; }
    Counter(const Counter& other) : value(other.value) { ++alive; }
    ~Counter() { --alive; }

    int64_t get() const { return value; }
    void add(int64_t x) { value += x; }
};

void construct(Counter* self, int64_t value) {
    new (self) Counter(value);
}

int64_t twice(int64_t x) {
    return x * 2;
}

SQInteger rawAnswer(HSQUIRRELVM vm) {
    sq_pushinteger(vm, 42);
    return 1;
}

enum class Colour : int32_t { Red, Green };

} // namespace

TEST_CASE("Free functions, lambdas and raw functions are callable from scripts") {
    auto vm = sqwrap::Vm::create();
    int64_t offset = 10;

    auto& root = vm->getRootTable();
    REQUIRE(root.registerFunction("twice", &twice));
    REQUIRE(root.registerFunction("shift", [offset](int64_t x) { return x + offset; }));
    REQUIRE(root.registerFunction("greet", [](const std::string_view& name) { return "hi " + std::string(name); }));
    REQUIRE(root.registerFunction("terminated", [](const str::NullTerminatedString& s) {
        return static_cast<int64_t>(std::string_view(s.c_str()).size());
    }));
    REQUIRE(root.registerFunction("narrow", [](uint8_t x) { return x; }));
    REQUIRE(root.registerFunction("colour", [](Colour c) { return c == Colour::Green; }));
    REQUIRE(root.registerRawFunction("answer", &rawAnswer));

    REQUIRE(run(*vm, "a <- twice(21); b <- shift(1); c <- greet(\"bob\"); d <- terminated(\"four\");"
                     "e <- narrow(255); f <- colour(1); g <- answer();"));
    CHECK(get<int64_t>(*vm, "a") == 42);
    CHECK(get<int64_t>(*vm, "b") == 11);
    CHECK(get<std::string>(*vm, "c") == "hi bob");
    CHECK(get<int64_t>(*vm, "d") == 4);
    CHECK(get<int64_t>(*vm, "e") == 255);
    CHECK(get<bool>(*vm, "f"));
    CHECK(get<int64_t>(*vm, "g") == 42);

    LogCapture log;
    CHECK_FALSE(run(*vm, "narrow(256);"));
    CHECK(log.all().find("No overload matched arguments") != std::string::npos);
}

TEST_CASE("Overloads are selected by argument type and count") {
    auto vm = sqwrap::Vm::create();
    REQUIRE(vm->getRootTable().registerFunction(
        "kind", [](int64_t) { return int64_t(1); }, [](float) { return int64_t(2); },
        [](const std::string_view&) { return int64_t(3); }, [](int64_t, int64_t) { return int64_t(4); }));

    REQUIRE(run(*vm, "a <- kind(1); b <- kind(1.5); c <- kind(\"x\"); d <- kind(1, 2);"));
    CHECK(get<int64_t>(*vm, "a") == 1);
    CHECK(get<int64_t>(*vm, "b") == 2);
    CHECK(get<int64_t>(*vm, "c") == 3);
    CHECK(get<int64_t>(*vm, "d") == 4);

    LogCapture log;
    CHECK_FALSE(run(*vm, "kind(null);"));
    CHECK(log.all().find("overloads:") != std::string::npos);
}

TEST_CASE("Classes construct, call members, clone and destruct") {
    Counter::alive = 0;
    {
        auto vm = sqwrap::Vm::create();
        auto clazz = vm->getOrCreateClass<Counter>("Counter");
        REQUIRE(clazz.has_value());
        REQUIRE(clazz->registerConstructor(&construct));
        REQUIRE(clazz->registerDefaultCloned());
        REQUIRE(clazz->registerMemberFunction("get", &Counter::get));
        REQUIRE(clazz->registerMemberFunction("add", &Counter::add));
        REQUIRE(vm->getRootTable().registerFunction("sum",
                                                    [](Counter* a, const Counter& b) { return a->value + b.value; }));

        REQUIRE(run(*vm, "local a = Counter(5); a.add(2); local b = clone a; b.add(1);"
                         "x <- a.get(); y <- b.get(); z <- sum(a, b); kept <- a;"));
        CHECK(get<int64_t>(*vm, "x") == 7);
        CHECK(get<int64_t>(*vm, "y") == 8);
        CHECK(get<int64_t>(*vm, "z") == 15);
        CHECK(vm->getClass<Counter>().has_value());
    }
    CHECK(Counter::alive == 0);
}

TEST_CASE("Tables and arrays can be written, read and iterated") {
    auto vm = sqwrap::Vm::create();
    auto scope = vm->useInScope();

    sqwrap::Table table = vm->newTable();
    CHECK(table.set("one", int64_t(1)));
    CHECK(table.set("two", int64_t(2)));
    CHECK(table.size() == 2);

    int64_t sum = 0;
    for (auto it = table.begin(); it != table.end(); ++it) {
        sum += it->second.value<int64_t>().value_or(100);
    }
    CHECK(sum == 3);

    CHECK(table.erase("one"));
    CHECK_FALSE(table.get<int64_t>("one").has_value());

    sqwrap::Array array = vm->newArray(2);
    CHECK(array.set(int64_t(1), int64_t(7)));
    CHECK(array.get<int64_t>(int64_t(1)) == 7);
    CHECK(array.isArray());
}

TEST_CASE("Script functions and closures can be called from C++") {
    auto vm = sqwrap::Vm::create();
    REQUIRE(run(*vm, "function add(a, b) { return a + b; }"));

    CHECK(vm->getRootTable().invoke<int64_t>("add", int64_t(2), int64_t(3)) == 5);
    CHECK_FALSE(vm->getRootTable().invoke<int64_t>("missing").has_value());

    auto scope = vm->useInScope();
    auto closure = vm->getRootTable().get<sqwrap::Closure>("add");
    REQUIRE(closure.has_value());
    CHECK(closure->invoke<int64_t>(int64_t(4), int64_t(5)) == 9);
}

TEST_CASE("Script output and errors reach the log callback") {
    auto vm = sqwrap::Vm::create();
    LogCapture log;

    REQUIRE(run(*vm, "print(\"hello\");"));
    REQUIRE_FALSE(messages.empty());
    CHECK(messages.front().level == sqwrap::LogLevel::Info);
    CHECK(messages.front().text == "hello");

    CHECK_FALSE(run(*vm, "throw \"boom\";"));
    CHECK(log.all().find("boom") != std::string::npos);
    CHECK_FALSE(run(*vm, "this is not squirrel"));
}

TEST_CASE("Handles can outlive their VM, and Vm::get finds the owner") {
    std::optional<sqwrap::Table> table;
    std::weak_ptr<sqwrap::Vm> weak;
    {
        auto vm = sqwrap::Vm::create();
        weak = vm;
        {
            auto scope = vm->useInScope();
            table.emplace(vm->newTable());
            CHECK(sqwrap::Vm::get(sqwrap::ScopedVm::get()) == vm);
            CHECK(sqwrap::Vm::getFromScope() == vm);
        }
    }
    CHECK(weak.expired());
    table.reset();
}
