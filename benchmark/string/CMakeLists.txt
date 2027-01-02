set(SOURCE_FILES
	format.cpp
	inline_string.cpp
	null_terminated_string.cpp
	string_util.cpp
	temp_string_store.cpp
)

set(HEADER_FILES
	random_text.h
)

add_executable(string_benchmark ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(string_benchmark
  "string"
)

setupBenchmark(string_benchmark)
