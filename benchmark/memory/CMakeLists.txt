set(SOURCE_FILES
	compressed_pair.cpp
	tagged_ptr.cpp
)

add_executable(memory_benchmark ${SOURCE_FILES})

target_link_libraries(memory_benchmark
  memory
)

setupBenchmark(memory_benchmark)
