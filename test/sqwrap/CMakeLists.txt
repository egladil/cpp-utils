set(SOURCE_FILES
	sqwrap.cpp
	util_move.cpp
)

add_executable(sqwrap_test ${SOURCE_FILES})

target_link_libraries(sqwrap_test
  Catch2::Catch2WithMain
  sqwrap
)

set_target_properties(sqwrap_test PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(sqwrap_test)
