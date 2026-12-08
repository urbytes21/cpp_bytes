add_library(bridge SHARED bridge.cpp)

target_include_directories(bridge
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(bridge
	PRIVATE
		cppbytes::options
		Threads::Threads
)

add_library(sample_app SHARED sample_app.cpp)
target_link_libraries(sample_app
	PRIVATE
		bridge
		cppbytes::options
)

add_executable(demo_dlopen main.cpp)
target_link_libraries(demo_dlopen
	PRIVATE
		bridge
		cppbytes::options
		Threads::Threads
		${CMAKE_DL_LIBS}
)
target_compile_definitions(demo_dlopen
	PRIVATE SAMPLE_APP_PATH="$<TARGET_FILE:sample_app>"
)
add_dependencies(demo_dlopen sample_app)

if(CPPBYTES_BUILD_TESTS)
	add_test(NAME demo:dlopen COMMAND demo_dlopen)
	set_tests_properties(demo:dlopen PROPERTIES LABELS "demo" TIMEOUT 30)
endif()
