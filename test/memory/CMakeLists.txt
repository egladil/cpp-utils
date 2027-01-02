set(SOURCE_FILES
	compressed_pair.cpp
	tagged_ptr.cpp
	tagged_ptr_hash.cpp
)

add_executable(memory_test ${SOURCE_FILES})

target_link_libraries(memory_test
  Catch2::Catch2WithMain
  memory
)

set_target_properties(memory_test PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(memory_test)
