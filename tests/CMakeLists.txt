include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

add_executable(math_utils_test math_utils_test.cpp)
target_link_libraries(math_utils_test PRIVATE math_utils GTest::gtest_main)

add_executable(map_test map_test.cpp)
target_link_libraries(map_test PRIVATE pathfinding_map GTest::gtest_main)

add_executable(pathfinding_test pathfinding_test.cpp)
target_link_libraries(pathfinding_test PRIVATE pathfinding GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(math_utils_test)
gtest_discover_tests(map_test)
gtest_discover_tests(pathfinding_test)
