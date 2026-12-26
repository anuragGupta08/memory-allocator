cmake_minimum_required(VERSION 3.20)

project(memory_allocator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core allocator library
add_library(memory_allocator
    src/implicit_allocator.cpp
    src/bump_allocator.cpp
    src/statistics.cpp
    src/heap_validation.cpp
)

target_include_directories(memory_allocator PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Interactive CLI application
add_executable(allocator_cli
    src/main.cpp
    src/allocator_cli.cpp
)

target_link_libraries(allocator_cli PRIVATE memory_allocator)

# Bump allocator tests
add_executable(memory_allocator_tests
    tests/bump_allocator_tests.cpp
)

target_link_libraries(memory_allocator_tests PRIVATE memory_allocator)

# Implicit allocator tests
add_executable(implicit_test
    tests/implicit_allocator_test.cpp
)

target_link_libraries(implicit_test PRIVATE memory_allocator)

# Testing configuration
enable_testing()

add_test(NAME BumpAllocatorTest COMMAND memory_allocator_tests)
add_test(NAME ImplicitAllocatorTest COMMAND implicit_test)