add_executable(mini-redis
    main.cpp
    server.cpp
    command_parser.cpp
    store.cpp
)

target_include_directories(mini-redis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
