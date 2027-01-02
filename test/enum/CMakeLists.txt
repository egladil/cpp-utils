set(SOURCE_FILES
	headers.cpp
	enum_iterator.cpp
	enum_limits.cpp
	enum_set.cpp
)

set(HEADER_FILES
	test_enums.h
)

add_executable(enum_test ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(enum_test
  Catch2::Catch2WithMain
  enum
)

set_target_properties(enum_test PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(enum_test)
