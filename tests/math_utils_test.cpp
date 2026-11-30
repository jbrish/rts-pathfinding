/**
 * @file math_utils_test.cpp
 * @brief Tests for add().
 */
#include <gtest/gtest.h>

#include "pathfinding/math_utils.h"

TEST(MathUtilsTest, AddsPositiveIntegers) {
    EXPECT_EQ(pathfinding::add(2, 3), 5);
}

TEST(MathUtilsTest, AddsNegativeIntegers) {
    EXPECT_EQ(pathfinding::add(-4, -6), -10);
    EXPECT_EQ(pathfinding::add(-4, 6), 2);
}

TEST(MathUtilsTest, AddsZero) {
    EXPECT_EQ(pathfinding::add(0, 0), 0);
    EXPECT_EQ(pathfinding::add(7, 0), 7);
}
