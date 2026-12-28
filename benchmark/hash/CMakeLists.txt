set(SOURCE_FILES
	hash.cpp
)

add_executable(hash_benchmark ${SOURCE_FILES})

target_link_libraries(hash_benchmark
  hash
)

setupBenchmark(hash_benchmark)
