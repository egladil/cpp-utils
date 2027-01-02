if(TARGET magic_enum::magic_enum)
	return()
endif()

# 0.9.4 moved the header to <magic_enum/magic_enum.hpp>.
find_package(magic_enum 0.9.4 CONFIG QUIET)
if(NOT magic_enum_FOUND)
	include(FetchContent)
	FetchContent_Declare(
		magic_enum
		GIT_REPOSITORY https://github.com/Neargye/magic_enum
		GIT_TAG        v0.9.8
		GIT_SHALLOW    ON
	)
	FetchContent_MakeAvailable(magic_enum)
endif()
