#include <benchmark/benchmark.h>

#include <stdint.h>
#include <string>
#include <string_view>

#include <sqwrap.h>

#include "script.h"

namespace {
int64_t addOne(int64_t x) {
    return x + 1;
}

SQInteger rawAddOne(HSQUIRRELVM vm) {
    SQInteger x = 0;
    if (SQ_FAILED(sq_getinteger(vm, 2, &x))) {
        return sq_throwerror(vm, "Not an integer");
    }

    sq_pushinteger(vm, x + 1);
    return 1;
}

SQInteger rawLength(HSQUIRRELVM vm) {
    const SQChar* data = nullptr;
    SQInteger size = 0;
    if (SQ_FAILED(sq_getstringandsize(vm, 2, &data, &size))) {
        return sq_throwerror(vm, "Not a string");
    }

    benchmark::DoNotOptimize(data);
    sq_pushinteger(vm, size);
    return 1;
}

void callFunction(benchmark::State& state, Script& script, bool registered, const std::string& arguments,
                  int64_t expected, const std::string& setup = "") {
    const std::string source = "function run(n) { " + setup +
                               "local total = 0; for (local i = 0; i < n; i++) total += f(" + arguments +
                               "); return total; }";
    if (!registered || !script.run(source)) {
        state.SkipWithError("Setup failed");
        return;
    }

    runCalls(state, script, expected);
}

void emptyLoop(benchmark::State& state) {
    Script script;
    if (!script.run("function run(n) { local total = 0; for (local i = 0; i < n; i++) total += i; return total; }")) {
        state.SkipWithError("Setup failed");
        return;
    }

    runCalls(state, script, IndexSum);
}

void freeFunction(benchmark::State& state) {
    Script script;
    const bool registered = script.vm->getRootTable().registerFunction("f", &addOne);

    callFunction(state, script, registered, "i", IndexSum + CallCount);
}

void capturingLambda(benchmark::State& state) {
    int64_t offset = 1;
    benchmark::DoNotOptimize(offset);

    Script script;
    const bool registered = script.vm->getRootTable().registerFunction("f", [offset](int64_t x) { return x + offset; });

    callFunction(state, script, registered, "i", IndexSum + CallCount);
}

void rawFunction(benchmark::State& state) {
    Script script;
    const bool registered = script.vm->getRootTable().registerRawFunction("f", &rawAddOne);

    callFunction(state, script, registered, "i", IndexSum + CallCount);
}

void arguments(benchmark::State& state) {
    Script script;
    auto& root = script.vm->getRootTable();

    bool registered = false;
    std::string list;
    switch (state.range(0)) {
    case 0: registered = root.registerFunction("f", []() { return int64_t(1); }); break;
    case 1:
        registered = root.registerFunction("f", [](int64_t a) { return a; });
        list = "i";
        break;
    case 4:
        registered =
            root.registerFunction("f", [](int64_t a, int64_t b, int64_t c, int64_t d) { return a + b + c + d; });
        list = "i, i, i, i";
        break;
    case 8:
        registered = root.registerFunction("f", [](int64_t a, int64_t b, int64_t c, int64_t d, int64_t e, int64_t f,
                                                   int64_t g, int64_t h) { return a + b + c + d + e + f + g + h; });
        list = "i, i, i, i, i, i, i, i";
        break;
    }

    const int64_t expected = state.range(0) == 0 ? CallCount : IndexSum * state.range(0);
    callFunction(state, script, registered, list, expected);
}

template <typename Register> void stringArgument(benchmark::State& state, Register registerFunction) {
    Script script;
    const bool registered = registerFunction(script.vm->getRootTable());

    const std::string setup = "local s = \"" + std::string(state.range(0), 'a') + "\"; ";
    callFunction(state, script, registered, "s", CallCount * state.range(0), setup);
}

void stringViewArgument(benchmark::State& state) {
    stringArgument(state, [](sqwrap::Table& root) {
        return root.registerFunction("f", [](const std::string_view& s) {
            const char* data = s.data();
            benchmark::DoNotOptimize(data);
            return static_cast<int64_t>(s.size());
        });
    });
}

void nullTerminatedStringArgument(benchmark::State& state) {
    stringArgument(state, [](sqwrap::Table& root) {
        return root.registerFunction("f", [](const str::NullTerminatedString& s) {
            const char* data = s.c_str();
            benchmark::DoNotOptimize(data);
            return static_cast<int64_t>(s.size());
        });
    });
}

void rawStringArgument(benchmark::State& state) {
    stringArgument(state, [](sqwrap::Table& root) { return root.registerRawFunction("f", &rawLength); });
}

template <size_t Count> bool registerOverloads(sqwrap::Table& root) {
    const auto integer = [](int64_t x) { return x; };
    const auto real = [](float) { return int64_t(-1); };
    const auto boolean = [](bool) { return int64_t(-1); };
    const auto string = [](const std::string_view&) { return int64_t(-1); };
    const auto table = [](const sqwrap::Table&) { return int64_t(-1); };
    const auto array = [](const sqwrap::Array&) { return int64_t(-1); };
    const auto closure = [](const sqwrap::Closure&) { return int64_t(-1); };
    const auto pointer = [](const sqwrap::UserPointer&) { return int64_t(-1); };

    const auto copy = [](auto value) { return value; };

    if constexpr (Count == 1) {
        return root.registerFunction("f", copy(integer));
    } else if constexpr (Count == 2) {
        return root.registerFunction("f", copy(integer), copy(real));
    } else if constexpr (Count == 4) {
        return root.registerFunction("f", copy(integer), copy(real), copy(boolean), copy(string));
    } else {
        static_assert(Count == 8);
        return root.registerFunction("f", copy(integer), copy(real), copy(boolean), copy(string), copy(table),
                                     copy(array), copy(closure), copy(pointer));
    }
}

template <size_t Count> void overloads(benchmark::State& state) {
    Script script;
    const bool registered = registerOverloads<Count>(script.vm->getRootTable());

    callFunction(state, script, registered, "i", IndexSum);
}

BENCHMARK(emptyLoop);
BENCHMARK(freeFunction);
BENCHMARK(capturingLambda);
BENCHMARK(rawFunction);
BENCHMARK(arguments)->Arg(0)->Arg(1)->Arg(4)->Arg(8);
BENCHMARK(stringViewArgument)->Arg(8)->Arg(512);
BENCHMARK(nullTerminatedStringArgument)->Arg(8)->Arg(512);
BENCHMARK(rawStringArgument)->Arg(8)->Arg(512);
BENCHMARK(overloads<1>);
BENCHMARK(overloads<2>);
BENCHMARK(overloads<4>);
BENCHMARK(overloads<8>);
} // namespace
