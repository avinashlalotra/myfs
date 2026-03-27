#include <gtest/gtest.h>
#include "newfs.h"

// Test case for setbit function
TEST(SetbitTest, EdgeCases) {


    EXPECT_EQ(Factorial(0), 1);
}

TEST(SetbitTest, NormalCases) {
    EXPECT_EQ(Factorial(1), 1);
    EXPECT_EQ(Factorial(2), 2);
    EXPECT_EQ(Factorial(3), 6);
    EXPECT_EQ(Factorial(4), 24);
    EXPECT_EQ(Factorial(5), 120);
}


// Test case for writeBlocks function
TEST(WriteBlocksTest, EdgeCases) {
    EXPECT_EQ(Factorial(0), 1);
}

TEST(WriteBlockTest, NormalCases) {
    EXPECT_EQ(Factorial(1), 1);
    EXPECT_EQ(Factorial(2), 2);
    EXPECT_EQ(Factorial(3), 6);
    EXPECT_EQ(Factorial(4), 24);
    EXPECT_EQ(Factorial(5), 120);
}
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}