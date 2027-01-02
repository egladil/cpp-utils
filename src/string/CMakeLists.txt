
set(HEADER_FILES
	include/inline_string.h
    include/string_util.h
    include/format_util.h
    include/null_terminated_string.h
    include/temp_string_store.h
)

add_library("string" INTERFACE)
target_include_directories("string" INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_link_libraries("string" INTERFACE fmt::fmt)

add_custom_target(string_ SOURCES ${HEADER_FILES})
