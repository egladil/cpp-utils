set(SOURCE_FILES
	enum_map.cpp
	enum_set.cpp
)

set(HEADER_FILES
	enums.h
)

add_executable(enum_benchmark ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(enum_benchmark
  enum
)

setupBenchmark(enum_benchmark)
