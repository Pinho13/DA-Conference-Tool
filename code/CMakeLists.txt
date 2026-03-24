cmake_minimum_required(VERSION 3.17)
project(ConferenceTool
    VERSION 1.0
    DESCRIPTION "Scientific Conference Organization Tool - DA 2026"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/CSVParser.cpp
    src/InputValidator.cpp
    src/AssignmentSolver.cpp
    src/OutputWriter.cpp
    src/Menu.cpp
)

# Executable
add_executable(conferenceTool ${SOURCES})

# Compiler warnings
target_compile_options(conferenceTool PRIVATE
    -Wall -Wextra -pedantic
)
