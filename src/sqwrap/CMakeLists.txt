set(SOURCE_FILES
	slot_object.cpp
	vm.cpp
)

set(HEADER_FILES
	include/sqwrap.h
	include/sqwrap/basic_types.h
	include/sqwrap/class.h
	include/sqwrap/closure.h
	include/sqwrap/config.h
	include/sqwrap/function.h
	include/sqwrap/function.inl
	include/sqwrap/log.h
	include/sqwrap/private_tag.h
	include/sqwrap/slot_object.h
	include/sqwrap/table.h
	include/sqwrap/timer.h
	include/sqwrap/traits.h
	include/sqwrap/vm.h
	include/sqwrap/vm.inl
	include/sqwrap/wrappers.h
	include/sqwrap/wrappers.inl
)

if(NOT TARGET fmt::fmt)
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
endif()

add_library(sqwrap ${SOURCE_FILES} ${HEADER_FILES})
target_compile_features(sqwrap PUBLIC cxx_std_23)
target_include_directories(sqwrap PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include/")

target_link_libraries(sqwrap PUBLIC
	"string"
	fmt::fmt
	squirrel::squirrel_static
	squirrel::sqstdlib_static
)

target_compile_options(sqwrap PUBLIC
	"$<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wno-gnu-string-literal-operator-template>"
)
