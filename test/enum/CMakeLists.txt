set(SOURCE_FILES
	headers.cpp
	enum_iterator.cpp
	enum_limits.cpp
	enum_map.cpp
	enum_optional.cpp
	enum_set.cpp
	tracked.cpp
)

set(HEADER_FILES
	test_enums.h
	tracked.h
)

add_executable(enum_test ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(enum_test
  Catch2::Catch2WithMain
  enum
)

set_target_properties(enum_test PROPERTIES FOLDER Tests)

add_library(enum_reject_default_invalid OBJECT EXCLUDE_FROM_ALL reject_default_invalid.cpp)
target_link_libraries(enum_reject_default_invalid enum)
set_target_properties(enum_reject_default_invalid PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(enum_test)

add_test(NAME enum_rejects_default_invalid_inside_limits
	COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target enum_reject_default_invalid --config $<CONFIG>)
set_tests_properties(enum_rejects_default_invalid_inside_limits
	PROPERTIES PASS_REGULAR_EXPRESSION "default invalid value lies within")
