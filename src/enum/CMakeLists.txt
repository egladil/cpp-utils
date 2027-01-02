
set(HEADER_FILES
	include/enum_limits.h
	include/enum_iterator.h
	include/enum_set.h
	include/enum_map.h
	include/enum_optional.h
)

add_library(enum INTERFACE)
target_include_directories(enum INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include/")
target_link_libraries(enum INTERFACE magic_enum::magic_enum)

add_custom_target(enum_ SOURCES ${HEADER_FILES})
