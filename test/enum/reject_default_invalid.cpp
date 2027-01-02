#include "enum_optional.h"
#include "test_enums.h"

/** @brief Must not compile: the default invalid value of a full 8-bit enum is one of its values. */
enums::EnumOptional<Full> rejected;
