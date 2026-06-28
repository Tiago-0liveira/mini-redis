include(FetchContent)

FetchContent_Declare(
				googletest
				GIT_REPOSITORY https://github.com/google/googletest.git
				GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(tests
				test_store.cpp
)

# Link against your source files + gtest
target_link_libraries(tests
				GTest::gtest_main
				mini-redis-lib
)

# The integration tests spawn the real server binary. Hand them its absolute
# path at compile time, and make sure it is (re)built before the tests run.
target_compile_definitions(tests PRIVATE
				MINI_REDIS_BINARY="$<TARGET_FILE:mini-redis>"
)
add_dependencies(tests mini-redis)

include(GoogleTest)
gtest_discover_tests(tests)
