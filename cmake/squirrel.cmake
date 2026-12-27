if(TARGET squirrel::squirrel_static)
	return()
endif()

include(FetchContent)

message("Configuring squirrel")

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

set(DISABLE_DYNAMIC ON)

if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
	set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

find_package(Git REQUIRED)

set(SQUIRREL_PATCH_CMD "${CMAKE_COMMAND}" "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}"
	"-DPATCH_FILE=${CMAKE_CURRENT_LIST_DIR}/squirrel.patch"
	-P "${CMAKE_CURRENT_LIST_DIR}/apply_patch.cmake")

FetchContent_Declare(
	squirrel
	GIT_REPOSITORY https://github.com/albertodemichelis/squirrel
	GIT_TAG        v3.2
	GIT_SHALLOW    ON
	GIT_PROGRESS   ON
	PATCH_COMMAND  ${SQUIRREL_PATCH_CMD}
)

FetchContent_MakeAvailable(squirrel)
