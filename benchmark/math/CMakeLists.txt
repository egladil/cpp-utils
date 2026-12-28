set(SOURCE_FILES
	int128.cpp
)

add_executable(math_benchmark ${SOURCE_FILES})

target_link_libraries(math_benchmark
  math
)

setupBenchmark(math_benchmark)
