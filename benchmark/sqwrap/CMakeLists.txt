set(SOURCE_FILES
	classes.cpp
	functions.cpp
	tables.cpp
	vm.cpp
)

set(HEADER_FILES
	script.h
)

add_executable(sqwrap_benchmark ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(sqwrap_benchmark
  sqwrap
)

setupBenchmark(sqwrap_benchmark)
