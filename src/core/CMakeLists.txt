add_library(cppbytes_core
	basics/Operators.cpp
)

target_compile_options(cppbytes_core PRIVATE -Wall -Wextra -Werror)
target_link_libraries(cppbytes_core PRIVATE cppbytes::harness)

add_library(cppbytes::core ALIAS cppbytes_core)