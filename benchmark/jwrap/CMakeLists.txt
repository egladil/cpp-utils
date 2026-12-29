set(SOURCE_FILES
	calls.cpp
	containers.cpp
	lookup.cpp
	objects.cpp
)

set(HEADER_FILES
	jvm.h
)

add_executable(jwrap_benchmark ${SOURCE_FILES} ${HEADER_FILES})

find_package(JNI REQUIRED)
target_include_directories(jwrap_benchmark PRIVATE ${JNI_INCLUDE_DIRS})

target_link_libraries(jwrap_benchmark
  jwrap
  ${JAVA_JVM_LIBRARY}
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	target_compile_options(jwrap_benchmark PRIVATE -Wno-gnu-string-literal-operator-template)
endif()

setupBenchmark(jwrap_benchmark)

if(WIN32)
	get_filename_component(JAVA_JVM_DIRECTORY "${JAVA_JVM_LIBRARY}" DIRECTORY)
	set_property(TEST jwrap_benchmark APPEND PROPERTY
		ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${JAVA_JVM_DIRECTORY}/../bin/server")
endif()
