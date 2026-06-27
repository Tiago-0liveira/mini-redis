cmake_minimum_required(VERSION 3.16)
project(mini-redis
    VERSION 0.1.0
    LANGUAGES CXX
)

# This is the important part — enforce modern C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)    # no GNU extensions, pure standard

# Export compile_commands.json — your editor/LSP uses this
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings — treat these as non-negotiable platform-aware
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_subdirectory(src)
add_subdirectory(tests)
