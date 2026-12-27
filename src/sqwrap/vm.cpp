#include "sqwrap/vm.h"

#include <stdarg.h>
#include <stdexcept>
#include <stdio.h>

#include "format_util.h"
#include "null_terminated_string.h"
#include "sqwrap.h"
#include "sqwrap/config.h"

#include <sqstdaux.h>

namespace {

void emitLog(sqwrap::LogLevel level, const sqwrap::SourceLocation& source, const std::string_view& message) {
    sqwrap::LogCallback callback = sqwrap::Vm::getLogCallback();
    if (callback != nullptr) {
        callback(level, source, message);
        return;
    }

    FILE* stream = level == sqwrap::LogLevel::Info ? stdout : stderr;
    fwrite(message.data(), 1, message.size(), stream);
    fputc('\n', stream);
}

void maybeLog(HSQUIRRELVM vm, sqwrap::LogLevel level, const fmt::memory_buffer& buf) {
    if (buf.size() == 0) {
        return;
    }

    std::string_view str(buf.data(), buf.size());

    sqwrap::SourceLocation source;
    SQStackInfos stackInfo;

    if (SQ_SUCCEEDED(sq_stackinfos(vm, 1, &stackInfo))) {
        source.source = stackInfo.source;
        source.line = stackInfo.line;
        source.function = stackInfo.funcname;
    } else {
        sq_reseterror(vm);
    }

    emitLog(level, source, str);
}

void printFunction(HSQUIRRELVM vm, const SQChar* format, ...) {
    va_list args;
    va_start(args, format);
    maybeLog(vm, sqwrap::LogLevel::Info, str::formatVPrintF(format, args));
    va_end(args);
}

void errorFunction(HSQUIRRELVM vm, const SQChar* format, ...) {
    va_list args;
    va_start(args, format);
    maybeLog(vm, sqwrap::LogLevel::Error, str::formatVPrintF(format, args));
    va_end(args);
}

[[maybe_unused]] void debugFunction(HSQUIRRELVM vm, SQInteger type, const SQChar* sourceName, SQInteger line,
                                    const SQChar* functionName) {
    enum class Type {
        Line = 'l',
        Call = 'c',
        Return = 'r',
    };

    auto deadlockTimer = sqwrap::detail::DeadlockTimer::get();
    if (deadlockTimer == nullptr) {
        return;
    }

    auto runtime = deadlockTimer->getRunTime();
    std::chrono::milliseconds limit = deadlockTimer->data.nextWarning;

    if (runtime < limit) {
        return;
    }

    std::chrono::milliseconds nextWarning = std::chrono::duration_cast<std::chrono::milliseconds>(runtime);

    bool abort = false;
    sqwrap::LogLevel level = sqwrap::LogLevel::Warning;
    if (runtime < std::chrono::seconds(1)) {
        nextWarning += std::chrono::milliseconds(100);
        nextWarning = std::chrono::milliseconds((nextWarning.count() / 100) * 100);
        deadlockTimer->data.nextWarning = nextWarning;
    } else if (runtime < std::chrono::seconds(10)) {
        nextWarning += std::chrono::seconds(1);
        nextWarning = std::chrono::milliseconds((nextWarning.count() / 1000) * 1000);
        deadlockTimer->data.nextWarning = nextWarning;
        level = sqwrap::LogLevel::Error;
    } else {
        abort = true;
        level = sqwrap::LogLevel::Critical;
    }

    fmt::memory_buffer message =
        str::formatPrintF("Script taking longer than %lld ms.", static_cast<long long>(limit.count()));
    emitLog(level, {sourceName, static_cast<int>(line), functionName}, {message.data(), message.size()});

    if (abort && false) {
        sqstd_printcallstack(vm);
        throw std::runtime_error("Runaway script");
    }
}
} // namespace

sqwrap::Vm::Vm(detail::PrivateTag<Vm>, int64_t initialStackSize) : vm(sq_open(initialStackSize)), owner(true) {
    assert(vm != nullptr);
}

sqwrap::Vm::Vm(detail::PrivateTag<Vm>, HSQUIRRELVM vm) : vm(vm), owner(false) {
    assert(sq_getforeignptr(vm) == nullptr);
}

sqwrap::Vm::~Vm() {
    if (vm == nullptr) {
        return;
    }

    rootTable.reset();

    SelfReference* foreign = static_cast<SelfReference*>(sq_getforeignptr(vm));
    if (foreign != nullptr) {
        {
            auto ptr = foreign->lock();
            assert(ptr == nullptr || ptr.get() == this);
        }

        delete foreign;
        sq_setforeignptr(vm, nullptr);
    }

    if (owner) {
        sq_close(vm);
    }
}

void sqwrap::Vm::init(const std::shared_ptr<Vm>& ptr) {
    self = ptr;

    sq_setprintfunc(vm, &printFunction, &errorFunction);
    // sq_setnativedebughook(vm, &debugFunction);
    sqstd_seterrorhandlers(vm);

    HSQOBJECT object;
    sq_resetobject(&object);

    sq_pushroottable(vm);
    sq_getstackobj(vm, -1, &object);
    sq_pop(vm, 1);

    rootTable.emplace(ptr, std::move(object));
}

std::shared_ptr<sqwrap::Vm> sqwrap::Vm::create(int64_t initialStackSize) {
    std::shared_ptr<Vm> ptr = std::make_shared<Vm>(detail::PrivateTag<Vm>(), initialStackSize);
    ptr->init(ptr);

    SelfReference* foreign = new SelfReference(ptr);
    sq_setforeignptr(ptr->vm, foreign);

    return ptr;
}

std::shared_ptr<sqwrap::Vm> sqwrap::Vm::get(HSQUIRRELVM vm) {
    SelfReference* foreign = static_cast<SelfReference*>(sq_getforeignptr(vm));
    if (foreign != nullptr) {
        auto self = foreign->lock();
        if (self != nullptr) {
            return self;
        }
    }

    std::shared_ptr<Vm> ptr = std::make_shared<Vm>(detail::PrivateTag<Vm>(), vm);
    ptr->init(ptr);

    return ptr;
}

bool sqwrap::Vm::execute(const fmt::memory_buffer& buf, const std::string_view& sourceName) {
    SQWRAP_ZONE_SCOPED;

    str::NullTerminatedString sourceNameTerminated(sourceName);

    return ScopedVm::invoke(*this, [&]() {
        if (SQ_FAILED(sq_compilebuffer(ScopedVm::get(), buf.data(), buf.size(), sourceNameTerminated.c_str(), true))) {
            return false;
        }

        sq_pushroottable(ScopedVm::get());

        bool result = SQ_SUCCEEDED(sq_call(ScopedVm::get(), 1, false, true));

        detail::pop(1);

        return result;
    });
}
