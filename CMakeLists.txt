cmake_minimum_required(VERSION 3.10)
project(typewriter C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(typewriter
    src/main.c
    src/typing.c
    src/words.c
    src/graph.c
)

target_include_directories(typewriter PRIVATE include src)
target_compile_options(typewriter PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS typewriter DESTINATION bin)
