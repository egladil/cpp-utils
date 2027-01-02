set(SOURCE_FILES
	fnv1a.cpp
	murmur.cpp
	xor_fold.cpp
)

set(HEADER_FILES
)

add_executable(hash_test ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(hash_test
  Catch2::Catch2WithMain
  "hash"
)

set_target_properties(hash_test PROPERTIES FOLDER Tests)

include(CTest)
include(Catch)
catch_discover_tests(hash_test)
