#include <string>
#include <vector>

#include "sqwrap.h"

#include "private_tag.h"
#include "timer.h"

#include <cstdint>
#include <type_traits>

static_assert(std::is_same_v<sqwrap::detail::DeadlockTimer, util::ScopedTimer<sqwrap::detail::DeadlockTimerData>>);
static_assert(std::is_constructible_v<sqwrap::Vm, util::PrivateTag<sqwrap::Vm>, std::int64_t>);
