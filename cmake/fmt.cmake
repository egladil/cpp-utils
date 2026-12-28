if(TARGET fmt::fmt)
	return()
endif()

find_package(fmt CONFIG QUIET)
if(NOT fmt_FOUND)
	include(FetchContent)
	FetchContent_Declare(
		fmt
		GIT_REPOSITORY https://github.com/fmtlib/fmt
		GIT_TAG        11.2.0
		GIT_SHALLOW    ON
	)
	FetchContent_MakeAvailable(fmt)
endif()
