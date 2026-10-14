add_library(cppbytes_harness STATIC
    src/CommandLine.cpp
    src/Logger.cpp
    src/Menu.cpp
    src/Registry.cpp
    src/Runner.cpp
)

add_library(cppbytes::harness ALIAS cppbytes_harness)

target_include_directories(cppbytes_harness
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)