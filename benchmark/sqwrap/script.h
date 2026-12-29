#pragma once

#include <benchmark/benchmark.h>

#include <memory>
#include <stdint.h>
#include <string_view>

#include <sqwrap.h>

constexpr int64_t CallCount = 1000;

struct Script {
    std::shared_ptr<sqwrap::Vm> vm = sqwrap::Vm::create();
    sqwrap::ScopedVm scope = vm->useInScope();
    const SQInteger stackTop = sq_gettop(sqwrap::ScopedVm::get());

    bool run(std::string_view source) {
        fmt::memory_buffer buf;
        buf.append(source);
        return vm->execute(buf, "benchmark");
    }

    void checkStack(benchmark::State& state) const {
        if (sq_gettop(sqwrap::ScopedVm::get()) != stackTop) {
            state.SkipWithError("The stack is unbalanced");
        }
    }
};

inline void runCalls(benchmark::State& state, Script& script, int64_t expected) {
    for (auto _ : state) {
        const auto result = script.vm->getRootTable().invoke<int64_t>("run", int64_t(CallCount));
        if (result != expected) {
            state.SkipWithError("The script failed or returned the wrong value");
            break;
        }
    }

    script.checkStack(state);
    state.SetItemsProcessed(state.iterations() * CallCount);
}

constexpr int64_t IndexSum = CallCount * (CallCount - 1) / 2;
