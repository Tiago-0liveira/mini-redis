add_library(mini-redis-lib STATIC
    server.cpp
    command_parser.cpp
    store.cpp
    command.cpp
    command_executor.cpp
    response_builder.cpp
)

target_include_directories(mini-redis-lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(mini-redis main.cpp)
target_link_libraries(mini-redis PRIVATE mini-redis-lib)
