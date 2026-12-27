#pragma once

#include "sqwrap/function.h"

#include <functional>

#include <squirrel.h>

#include "format_util.h"
#include "null_terminated_string.h"

#include "sqwrap/basic_types.h"
#include "sqwrap/table.h"
#include "sqwrap/traits.h"
#include "sqwrap/wrappers.h"
#include "sqwrap/wrappers.inl"

template <typename Traits> SQInteger sqwrap::detail::rawFunctionWrapperPointer(HSQUIRRELVM vm) {
    using Function = typename Traits::storage_type;

    SQUserPointer userPointer = nullptr;
    if (SQ_FAILED(sq_getuserpointer(vm, -1, &userPointer))) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    if (userPointer == nullptr) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    Function function = static_cast<Function>(userPointer);
    return std::invoke(function, vm);
}

template <typename Traits> SQInteger sqwrap::detail::rawFunctionWrapperData(HSQUIRRELVM vm) {
    using Function = typename Traits::storage_type;

    SQUserPointer dataPointer = nullptr;
    if (SQ_FAILED(sq_getuserdata(vm, -1, &dataPointer, nullptr))) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    if (dataPointer == nullptr) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    Function* function = static_cast<Function*>(dataPointer);
    if constexpr (has_nullptr_compare_v<Function>) {
        if (*function == nullptr) {
            return sq_throwerror(vm, "Invalid function pointer");
        }
    } else if constexpr (has_boolean_not_v<Function>) {
        if (!*function) {
            return sq_throwerror(vm, "Invalid function pointer");
        }
    }

    return std::invoke(*function, vm);
}

namespace sqwrap {
namespace detail {
template <typename TArgFunction> struct ConvertArgumentsHelper {
    template <typename TArgStorage> decltype(auto) operator()(TArgStorage&& value) {
        return TypeHandler<TArgFunction>::convert(value);
    }
};
} // namespace detail
} // namespace sqwrap

template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) sqwrap::detail::convertArguments(std::tuple<TArgStorage...>&& Storage,
                                                TupleTag<std::tuple<TArgFunction...>>) {
    static_assert(sizeof...(TArgStorage) == sizeof...(TArgFunction));
    if constexpr (std::is_same_v<std::tuple<TArgStorage...>, std::tuple<TArgFunction...>>) {
        return std::move(Storage);
    } else {
        return tuple_transform_x<ConvertArgumentsHelper, std::tuple<TArgFunction...>>(std::move(Storage));
    }
}

template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) sqwrap::detail::convertArguments(std::tuple<TArgStorage...>& Storage,
                                                TupleTag<std::tuple<TArgFunction...>>) {
    static_assert(sizeof...(TArgStorage) == sizeof...(TArgFunction));
    if constexpr (std::is_same_v<std::tuple<TArgStorage...>, std::tuple<TArgFunction...>>) {
        return Storage;
    } else {
        return tuple_transform_x<ConvertArgumentsHelper, std::tuple<TArgFunction...>>(Storage);
    }
}

template <typename... TArgStorage, typename... TArgFunction>
decltype(auto) sqwrap::detail::convertArguments(const std::tuple<TArgStorage...>& Storage,
                                                TupleTag<std::tuple<TArgFunction...>>) {
    static_assert(sizeof...(TArgStorage) == sizeof...(TArgFunction));
    if constexpr (std::is_same_v<std::tuple<TArgStorage...>, std::tuple<TArgFunction...>>) {
        return Storage;
    } else {
        return tuple_transform_x<ConvertArgumentsHelper, std::tuple<TArgFunction...>>(Storage);
    }
}

template <typename Traits, typename F, typename TArgTuple>
SQInteger sqwrap::detail::functionWrapperInvoke(F&& op, TArgTuple&& args) {
    constexpr bool isVoidReturn = std::is_void_v<typename Traits::return_type>;
    constexpr bool isOptionalReturn = is_optional_v<typename Traits::return_type>;

    if constexpr (isVoidReturn) {
        std::apply(std::forward<F>(op), std::forward<TArgTuple>(args));
        return 0;
    } else if constexpr (isOptionalReturn) {
        auto result = std::apply(std::forward<F>(op), std::forward<TArgTuple>(args));
        if (!result.has_value()) {
            TypeHandler<std::nullptr_t>::push(nullptr);
            return SQ_ERROR;
        }

        TypeHandler<decltype(*result)>::push(std::move(*result));
        return 1;
    } else {
        auto result = std::apply(std::forward<F>(op), std::forward<TArgTuple>(args));
        TypeHandler<decltype(result)>::push(std::move(result));
        return 1;
    }
}

template <typename T, typename Traits, typename F, typename TArgTuple>
SQInteger sqwrap::detail::memberFunctionWrapperInvokeCustomThis(HSQUIRRELVM vm, F&& function, TArgTuple&& args) {
    using ArgThis = std::tuple_element_t<0, typename Traits::arg_tuple>;

    std::optional<T> self = TypeHandler<T>::get(1);
    if (!self.has_value()) {
        return sq_throwerror(vm, "Invalid this pointer");
    }

    T& argThis = *self;

    if constexpr (std::is_pointer_v<ArgThis>) {
        auto argTuple = std::tuple_cat(std::tuple<ArgThis>(&argThis), std::forward<TArgTuple>(args));
        return functionWrapperInvoke<Traits>(std::forward<F>(function), argTuple);
    } else {
        auto argTuple = std::tuple_cat(std::tuple<ArgThis&>(argThis), std::forward<TArgTuple>(args));
        return functionWrapperInvoke<Traits>(std::forward<F>(function), argTuple);
    }
}

template <typename Traits, typename F, typename TArgTuple>
SQInteger sqwrap::detail::memberFunctionWrapperInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args) {
    using ArgThis = std::tuple_element_t<0, typename Traits::arg_tuple>;
    using Type = std::decay_t<std::remove_pointer_t<std::decay_t<ArgThis>>>;

    if constexpr (std::is_same_v<Type, HSQOBJECT>) {
        return memberFunctionWrapperInvokeCustomThis<HSQOBJECT, Traits>(vm, std::forward<F>(function),
                                                                        std::forward<TArgTuple>(args));
    } else if constexpr (std::is_same_v<Type, Table>) {
        return memberFunctionWrapperInvokeCustomThis<Table, Traits>(vm, std::forward<F>(function),
                                                                    std::forward<TArgTuple>(args));
    } else {
        SQUserPointer instance = nullptr;
        if (SQ_FAILED(sq_getinstanceup(vm, 1, &instance, nullptr, false))) {
            return sq_throwerror(vm, "Invalid this pointer");
        }

        if constexpr (std::is_same_v<ArgThis, SQUserPointer>) {
            return functionWrapperInvoke<Traits>(std::forward<F>(function), std::forward<TArgTuple>(args));
        } else {
            SQUserPointer typeTag = nullptr;
            if (SQ_FAILED(sq_gettypetag(vm, 1, &typeTag))) {
                return sq_throwerror(vm, "Invalid this pointer");
            }

            const std::type_info& typeInfo = *static_cast<std::type_info*>(typeTag);

            if (typeid(std::remove_pointer_t<ArgThis>) != typeInfo) {
                return sq_throwerror(vm, "Invalid this pointer");
            }

            if constexpr (std::is_pointer_v<ArgThis>) {
                ArgThis argThis = static_cast<ArgThis>(instance);
                auto argTuple = std::tuple_cat(std::tuple<ArgThis>(argThis), std::forward<TArgTuple>(args));
                return functionWrapperInvoke<Traits>(std::forward<F>(function), argTuple);
            } else {
                ArgThis& argThis = *static_cast<ArgThis*>(instance);
                auto argTuple = std::tuple_cat(std::tuple<ArgThis&>(argThis), std::forward<TArgTuple>(args));
                return functionWrapperInvoke<Traits>(std::forward<F>(function), argTuple);
            }
        }
    }
}

template <typename Traits, typename F, typename TArgTuple>
SQInteger sqwrap::detail::constructorWrapperInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args) {
    using ArgThis = std::tuple_element_t<0, typename Traits::arg_tuple>;
    using Type = std::decay_t<std::remove_pointer_t<std::decay_t<ArgThis>>>;

    SQInteger result =
        memberFunctionWrapperInvoke<Traits>(vm, std::forward<F>(function), std::forward<TArgTuple>(args));
    if (SQ_FAILED(result)) {
        return result;
    }

    setupDestructor<Type>(vm, 1);

    return result;
}

template <typename Traits, sqwrap::detail::MemberFunction memberFunction, typename F, typename TArgTuple>
SQInteger sqwrap::detail::functionWrapperSelectInvoke(HSQUIRRELVM vm, F&& function, TArgTuple&& args) {
    using TargetArgTuple = arg_tuple_t<Traits, memberFunction>;
    using TargetArgTag = TupleTag<TargetArgTuple>;

    auto convertedArgs = convertArguments(std::forward<TArgTuple>(args), TargetArgTag());

    if constexpr (memberFunction == MemberFunction::Constructor) {
        return constructorWrapperInvoke<Traits>(vm, std::forward<F>(function), convertedArgs);
    } else if constexpr (memberFunction == MemberFunction::Yes) {
        return memberFunctionWrapperInvoke<Traits>(vm, std::forward<F>(function), convertedArgs);
    } else {
        return functionWrapperInvoke<Traits>(std::forward<F>(function), convertedArgs);
    }
}

template <typename Traits, sqwrap::detail::MemberFunction memberFunction, typename F>
SQInteger sqwrap::detail::functionWrapperGetArguments(HSQUIRRELVM vm, F&& function, int64_t argumentCount) {
    using ArgTuple = type_handler_value_tuple_t<arg_tuple_t<Traits, memberFunction>>;
    using ArgTag = TupleTag<ArgTuple>;
    constexpr bool isVoidReturn = std::is_void_v<typename Traits::return_type>;

    std::optional<ArgTuple> args = getTuple(2, ArgTag());
    if (!args.has_value()) {
        argumentCount = argumentCount < 0 ? sq_gettop(vm) - 2 : argumentCount;

        if constexpr (!isVoidReturn) {
            sq_pushnull(vm);
        }

        return noMatchingOverload<memberFunction, typename Traits::type>(vm, argumentCount);
    }

    return functionWrapperSelectInvoke<Traits, memberFunction>(vm, function, *args);
}

template <typename Traits, sqwrap::detail::MemberFunction memberFunction>
SQInteger sqwrap::detail::functionWrapperPointer(HSQUIRRELVM vm) {
    using Function = typename Traits::storage_type;
    constexpr bool isVoidReturn = std::is_void_v<typename Traits::return_type>;

    ScopedVm scopedVm(vm, isVoidReturn ? 0 : 1);

    SQUserPointer userPointer = nullptr;
    if (SQ_FAILED(sq_getuserpointer(vm, -1, &userPointer))) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    if (userPointer == nullptr) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    static_assert(sizeof(Function) == sizeof(SQUserPointer));
    Function function = reinterpret_cast<Function>(userPointer);

    return functionWrapperGetArguments<Traits, memberFunction>(vm, function);
}

template <typename Traits, sqwrap::detail::MemberFunction memberFunction>
SQInteger sqwrap::detail::functionWrapperData(HSQUIRRELVM vm) {
    using Function = typename Traits::storage_type;
    constexpr bool isVoidReturn = std::is_void_v<typename Traits::return_type>;

    ScopedVm scopedVm(vm, isVoidReturn ? 0 : 1);

    SQUserPointer dataPointer = nullptr;
    if (SQ_FAILED(sq_getuserdata(vm, -1, &dataPointer, nullptr))) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    if (dataPointer == nullptr) {
        return sq_throwerror(vm, "Invalid function pointer");
    }

    Function* function = static_cast<Function*>(dataPointer);
    if constexpr (has_nullptr_compare_v<Function>) {
        if (*function == nullptr) {
            return sq_throwerror(vm, "Invalid function pointer");
        }
    } else if constexpr (has_boolean_not_v<Function>) {
        if (!*function) {
            return sq_throwerror(vm, "Invalid function pointer");
        }
    }

    return functionWrapperGetArguments<Traits, memberFunction>(vm, *function);
}

template <size_t OverloadIterator, sqwrap::detail::MemberFunction memberFunction, typename... FOps>
void sqwrap::detail::noMatchingOverloadError(HSQUIRRELVM vm, int64_t argumentCount, fmt::memory_buffer& buf) {
    if constexpr (OverloadIterator == 0) {
        buf.append(std::string_view("No overload matched arguments\n provided: ("));
        for (int64_t i = 0; i < argumentCount; ++i) {
            if (i > 0) {
                buf.append(std::string_view(", "));
            }
            buf.append(getTypeName(2 + i));
        }
        buf.append(std::string_view(")\n overloads:"));
    }

    buf.append(std::string_view("\n  "));

    using FCurrent = std::tuple_element_t<OverloadIterator, std::tuple<FOps...>>;
    using Traits = function_traits<FCurrent>;
    using ArgTuple = arg_tuple_t<Traits, memberFunction>;

    std::string_view returnTypeName = getTypeName(typeid(typename Traits::return_type));
    buf.append(returnTypeName);

    buf.append(std::string_view(" ("));
    typeNames(buf, TupleTag<ArgTuple>());
    buf.append(std::string_view(")"));

    if constexpr (OverloadIterator + 1 < sizeof...(FOps)) {
        noMatchingOverloadError<OverloadIterator + 1, memberFunction, FOps...>(vm, argumentCount, buf);
    }
}

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
SQInteger sqwrap::detail::noMatchingOverload(HSQUIRRELVM vm, int64_t argumentCount) {
    fmt::memory_buffer buf;
    noMatchingOverloadError<0, memberFunction, FOps...>(vm, argumentCount, buf);

    static constexpr char term = '\0';
    buf.append(&term, &term + sizeof(term));

    return sq_throwerror(vm, buf.data());
}

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
template <size_t OverloadIndex>
void sqwrap::detail::FunctionWrapperOverload<memberFunction, FOps...>::invokeBestOverload(HSQUIRRELVM vm,
                                                                                          size_t argumentCount,
                                                                                          size_t bestOverload,
                                                                                          SQInteger& result) {
    if (OverloadIndex != bestOverload) {
        return;
    }

    using FCurrent = std::tuple_element_t<OverloadIndex, std::tuple<FOps...>>;
    using Traits = function_traits<FCurrent>;
    using Function = std::tuple_element_t<OverloadIndex, decltype(overloads)>;
    constexpr bool isVoidReturn = std::is_void_v<typename Traits::return_type>;

    Function& function = std::get<OverloadIndex>(overloads);

    ScopedVm scopedVm(vm, isVoidReturn ? 0 : 1);

    result = functionWrapperGetArguments<Traits, memberFunction>(vm, function, argumentCount);
}

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
template <size_t OverloadIndex, size_t ArgumentIndex>
int32_t sqwrap::detail::FunctionWrapperOverload<memberFunction, FOps...>::evaluateArgumentsForOverload(
    HSQUIRRELVM vm, size_t argumentCount, size_t argumentIndex) {
    using FCurrent = std::tuple_element_t<OverloadIndex, std::tuple<FOps...>>;
    using Traits = function_traits<FCurrent>;
    using ArgTuple = arg_tuple_t<Traits, memberFunction>;

    int32_t score = 0;
    if constexpr (ArgumentIndex == std::tuple_size_v<ArgTuple>) {
        return argumentIndex == argumentCount ? 0 : -1;
    } else if constexpr (ArgumentIndex > std::tuple_size_v<ArgTuple>) {
        return -1;
    } else if (argumentCount != std::tuple_size_v<ArgTuple>) {
        return -1;
    } else {
        using ArgType = std::tuple_element_t<ArgumentIndex, ArgTuple>;
        using DecayedArg = std::decay_t<ArgType>;

        switch (TypeHandler<DecayedArg>::conversion(vm, static_cast<int64_t>(2 + argumentIndex))) {
        case Conversion::SameType: break;
        case Conversion::Implicit: ++score; break;
        case Conversion::Impossible: return -1; break;
        }
    }

    if constexpr (ArgumentIndex <= std::tuple_size_v<ArgTuple>) {
        int32_t subScore =
            evaluateArgumentsForOverload<OverloadIndex, ArgumentIndex + 1>(vm, argumentCount, argumentIndex + 1);
        if (subScore < 0) {
            return -1;
        }

        return score + subScore;
    }

    return -1;
}

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
template <size_t OverloadIndex>
void sqwrap::detail::FunctionWrapperOverload<memberFunction, FOps...>::findBestOverload(
    HSQUIRRELVM vm, size_t argumentCount, size_t& bestOverload, int32_t& bestScore, bool& ambiguous) {
    int32_t score = evaluateArgumentsForOverload<OverloadIndex>(vm, argumentCount, 0);
    if (score < 0) {
        return;
    }

    if (score < bestScore) {
        ambiguous = false;
        bestOverload = OverloadIndex;
        bestScore = score;
    } else if (score == bestScore) {
        ambiguous = true;
    }
}

template <sqwrap::detail::MemberFunction memberFunction, typename... FOps>
template <size_t... OverloadIndices>
SQInteger
sqwrap::detail::FunctionWrapperOverload<memberFunction, FOps...>::resolve(HSQUIRRELVM vm, size_t argumentCount,
                                                                          std::index_sequence<OverloadIndices...>) {
    size_t bestOverload = std::numeric_limits<size_t>::max();
    int32_t bestScore = std::numeric_limits<int32_t>::max();
    bool ambiguous = false;

    (findBestOverload<OverloadIndices>(vm, argumentCount, bestOverload, bestScore, ambiguous), ...);

    if (bestOverload == std::numeric_limits<size_t>::max() || ambiguous) {
        return noMatchingOverload<memberFunction, FOps...>(vm, static_cast<int64_t>(argumentCount));
    }

    SQInteger result = SQ_ERROR;

    (invokeBestOverload<OverloadIndices>(vm, argumentCount, bestOverload, result), ...);

    return result;
}

template <typename F> bool sqwrap::detail::pushRawFunction(F&& op) {
    using Traits = detail::function_traits<std::decay_t<F>>;
    using Function = typename Traits::storage_type;

    HSQUIRRELVM vm = ScopedVm::get();

    if constexpr (std::is_same_v<F, SQFUNCTION>) {
        sq_newclosure(vm, op, 0);
    } else if constexpr (Traits::use_pointer) {
        sq_pushuserpointer(vm, op);
        sq_newclosure(vm, &rawFunctionWrapperPointer<Traits>, 1);
    } else {
        Function* ptr = detail::pushNew<Function>(std::forward<F>(op));
        if (ptr == nullptr) {
            return false;
        }

        sq_newclosure(vm, &rawFunctionWrapperData<Traits>, 1);
    }

    return true;
}

template <sqwrap::detail::MemberFunction memberFunction, typename... F> bool sqwrap::detail::pushFunction(F&&... ops) {
    HSQUIRRELVM vm = ScopedVm::get();

    static_assert(sizeof...(F) > 0);

    if constexpr (sizeof...(F) == 1) {
        using FFirst = std::tuple_element_t<0, std::tuple<F...>>;
        using Traits = detail::function_traits<std::decay_t<FFirst>>;
        using Function = typename Traits::storage_type;

        if constexpr (Traits::use_pointer) {
            static_assert(sizeof(SQUserPointer) == sizeof(Function));
            Function ptr(std::forward<F>(ops)...);
            sq_pushuserpointer(vm, reinterpret_cast<SQUserPointer>(ptr));
            sq_newclosure(vm, &functionWrapperPointer<Traits, memberFunction>, 1);
        } else {
            Function* ptr = detail::pushNew<Function>(std::forward<F>(ops)...);
            if (ptr == nullptr) {
                return false;
            }

            sq_newclosure(vm, &functionWrapperData<Traits, memberFunction>, 1);
        }
    } else {
        using Function = FunctionWrapperOverload<memberFunction, F...>;
        using Traits = detail::function_traits<Function>;

        Function* ptr = detail::pushNew<Function>(std::forward<F>(ops)...);
        if (ptr == nullptr) {
            return false;
        }

        sq_newclosure(vm, &rawFunctionWrapperData<Traits>, 1);
    }

    return true;
}

template <typename F> bool sqwrap::detail::pushNamedRawFunction(const std::string_view& name, F&& op) {
    str::NullTerminatedString nullTerminatedName(name);

    bool result = pushRawFunction<F>(std::forward<F>(op));
    if (!result) {
        return false;
    }

    sq_setnativeclosurename(ScopedVm::get(), -1, nullTerminatedName.c_str());
    return true;
}

template <sqwrap::detail::MemberFunction memberFunction, typename... F>
bool sqwrap::detail::pushNamedFunction(const std::string_view& name, F&&... ops) {
    str::NullTerminatedString nullTerminatedName(name);

    bool result = pushFunction<memberFunction, F...>(std::forward<F>(ops)...);
    if (!result) {
        return false;
    }

    sq_setnativeclosurename(ScopedVm::get(), -1, nullTerminatedName.c_str());
    return true;
}

template <typename F>
bool sqwrap::detail::registerRawFunction(const HSQOBJECT& owner, const std::string_view& name, F&& op,
                                         StaticMember staticMember) {
    detail::StackRestore stackRestore;

    detail::push(owner);
    detail::push(name);

    if (!pushNamedRawFunction(name, std::forward<F>(op))) {
        return false;
    }

    return SQ_SUCCEEDED(sq_newslot(ScopedVm::get(), -3, staticMember == StaticMember::Yes ? SQTrue : SQFalse));
}

template <typename... F>
bool sqwrap::detail::registerFunction(const HSQOBJECT& owner, const std::string_view& name, F&&... ops) {
    detail::StackRestore stackRestore;

    detail::push(owner);
    detail::push(name);

    if (!pushNamedFunction<MemberFunction::No>(name, std::forward<F>(ops)...)) {
        return false;
    }

    return SQ_SUCCEEDED(sq_newslot(ScopedVm::get(), -3, SQTrue));
}

template <typename... F>
bool sqwrap::detail::registerMemberFunction(const HSQOBJECT& owner, const std::string_view& name, F&&... ops) {
    detail::StackRestore stackRestore;

    detail::push(owner);
    detail::push(name);

    if (!pushNamedFunction<MemberFunction::Yes>(name, std::forward<F>(ops)...)) {
        return false;
    }

    return SQ_SUCCEEDED(sq_newslot(ScopedVm::get(), -3, SQFalse));
}

template <typename... F> bool sqwrap::detail::registerConstructor(const HSQOBJECT& owner, F&&... ops) {
    detail::StackRestore stackRestore;

    detail::push(owner);
    detail::push("constructor");

    if (!pushNamedFunction<MemberFunction::Constructor>("constructor", std::forward<F>(ops)...)) {
        return false;
    }

    return SQ_SUCCEEDED(sq_newslot(ScopedVm::get(), -3, SQFalse));
}
