include(FetchContent)

get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT IS_MULTI_CONFIG AND (NOT CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
	message(WARNING "CPPUTILS_BENCHMARKS is on in a Debug build or without CMAKE_BUILD_TYPE, "
		"the timings will not be representative")
endif()

set(BENCHMARK_ENABLE_TESTING OFF)
set(BENCHMARK_ENABLE_WERROR OFF)
set(BENCHMARK_ENABLE_INSTALL OFF)
set(BENCHMARK_INSTALL_DOCS OFF)

FetchContent_Declare(
	benchmark
	GIT_REPOSITORY https://github.com/google/benchmark.git
	GIT_TAG        v1.10.0
	GIT_SHALLOW    ON
	GIT_PROGRESS   ON
)

FetchContent_MakeAvailable(benchmark)

enable_testing()

function(setupBenchmark target)
	target_link_libraries(${target} benchmark::benchmark_main)
	set_target_properties(${target} PROPERTIES FOLDER Benchmarks)
	add_test(NAME ${target} COMMAND ${target} --benchmark_dry_run)
	set_tests_properties(${target} PROPERTIES LABELS benchmark FAIL_REGULAR_EXPRESSION "ERROR OCCURRED")
endfunction()

function(putBenchmarkInFolder)
	set_target_properties(benchmark benchmark_main PROPERTIES FOLDER "Google Benchmark")
endfunction()
