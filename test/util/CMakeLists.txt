set(SOURCE_FILES
	headers.cpp
	cached_lookup.cpp
	for_each.cpp
	private_tag.cpp
	scoped_clear.cpp
	scoped_restore.cpp
	timer.cpp
)

find_package(Threads REQUIRED)

add_executable(util_test ${SOURCE_FILES})

target_link_libraries(util_test
  Catch2::Catch2WithMain
  Threads::Threads
  util
)

set_target_properties(util_test PROPERTIES FOLDER Tests)

add_library(util_reject_cached_temporary OBJECT EXCLUDE_FROM_ALL reject_cached_temporary.cpp)
target_link_libraries(util_reject_cached_temporary util)
set_target_properties(util_reject_cached_temporary PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(util_test)

add_test(NAME util_rejects_cached_reference_to_temporary
	COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target util_reject_cached_temporary --config $<CONFIG>)
set_tests_properties(util_rejects_cached_reference_to_temporary
	PROPERTIES PASS_REGULAR_EXPRESSION "cannot be referred to")
