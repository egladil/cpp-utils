
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("int main() { _BitInt(128) a = 0; unsigned _BitInt(8) b = 0; return static_cast<int>(a + b); }"
	CPPUTILS_TEST_BITINT)
if(CPPUTILS_TEST_BITINT)
	message(STATUS "math tests: _BitInt types are tested with ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
else()
	message(STATUS "math tests: _BitInt types are NOT tested, ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} has no _BitInt in C++")
endif()

set(SOURCE_FILES
	distance.cpp
	int128.cpp
	integer.cpp
	integer_types.cpp
	random.cpp
	sqrt.cpp
	vector.cpp
	vector_math.cpp
)

set(HEADER_FILES
)

add_executable(math_test ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(math_test
  Catch2::Catch2WithMain
  math
)

set_target_properties(math_test PROPERTIES FOLDER Tests)

# Aliasing bugs only show in optimised code, whatever the build type.
add_executable(math_alias_test vector_alias.cpp)
target_link_libraries(math_alias_test Catch2::Catch2WithMain math)
target_compile_options(math_alias_test PRIVATE "$<IF:$<CXX_COMPILER_ID:MSVC>,/O2,-O2>")
set_target_properties(math_alias_test PROPERTIES FOLDER Tests)

# The integer types behave differently with and without GNU extensions, so both dialects are built.
add_executable(math_strict_test integer.cpp integer_types.cpp sqrt.cpp)
target_link_libraries(math_strict_test Catch2::Catch2WithMain math)
set_target_properties(math_strict_test PROPERTIES FOLDER Tests CXX_EXTENSIONS OFF)
set_target_properties(math_test PROPERTIES CXX_EXTENSIONS ON)

foreach(test_target math_test math_strict_test)
	if(CPPUTILS_TEST_BITINT)
		target_compile_definitions(${test_target} PRIVATE CPPUTILS_TEST_BITINT)
	endif()
endforeach()

# The 128-bit classes of MSVC need more constant evaluation steps than the default allows.
foreach(test_target math_test math_strict_test)
	target_compile_options(${test_target} PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/constexpr:steps33554432>")
endforeach()

include(CTest)
include(Catch)
catch_discover_tests(math_strict_test TEST_SUFFIX " (strict)")
catch_discover_tests(math_test)
catch_discover_tests(math_alias_test)

# if consteval replaces std::is_constant_evaluated from C++23.
if("cxx_std_23" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
	add_executable(math_cxx23_test sqrt.cpp vector.cpp vector_math.cpp)
	target_compile_features(math_cxx23_test PRIVATE cxx_std_23)
	target_link_libraries(math_cxx23_test Catch2::Catch2WithMain math)
	set_target_properties(math_cxx23_test PROPERTIES FOLDER Tests)
	catch_discover_tests(math_cxx23_test TEST_SUFFIX " (C++23)")
endif()
