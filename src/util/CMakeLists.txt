
set(HEADER_FILES
	include/cached_lookup.h
	include/for_each.h
	include/private_tag.h
	include/scoped_clear.h
	include/scoped_restore.h
	include/timer.h
)

add_library(util INTERFACE)
target_include_directories(util INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include/")

add_custom_target(util_ SOURCES ${HEADER_FILES})
