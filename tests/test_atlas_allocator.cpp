#include <gtest/gtest.h>

#include "Rendering/AtlasAllocator.hpp"

namespace {

TEST(AtlasAllocatorTest, PacksSequentiallyAndWrapsRows) {
    Rendering::AtlasAllocator alloc(1000);

    auto r1 = alloc.Allocate(600, 400);
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(r1->x, 0);
    EXPECT_EQ(r1->y, 0);

    auto r2 = alloc.Allocate(400, 300);
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(r2->x, 600);
    EXPECT_EQ(r2->y, 0);

    // Does not fit on row 0 (600 + 400 + 200 > 1000), must wrap to y = max(400, 300) = 400
    auto r3 = alloc.Allocate(200, 250);
    ASSERT_TRUE(r3.has_value());
    EXPECT_EQ(r3->x, 0);
    EXPECT_EQ(r3->y, 400);
}

TEST(AtlasAllocatorTest, RejectsInvalidOrOversizedAllocations) {
    Rendering::AtlasAllocator alloc(512);

    EXPECT_FALSE(alloc.Allocate(0, 100).has_value());
    EXPECT_FALSE(alloc.Allocate(100, -5).has_value());
    EXPECT_FALSE(alloc.Allocate(513, 100).has_value());
    EXPECT_FALSE(alloc.Allocate(100, 513).has_value());
}

TEST(AtlasAllocatorTest, ReturnsNulloptWhenFullAndRecoversAfterReset) {
    Rendering::AtlasAllocator alloc(500);

    EXPECT_TRUE(alloc.Allocate(500, 300).has_value());
    EXPECT_FALSE(alloc.Allocate(500, 300).has_value());

    alloc.Reset();
    auto afterReset = alloc.Allocate(500, 300);
    ASSERT_TRUE(afterReset.has_value());
    EXPECT_EQ(afterReset->x, 0);
    EXPECT_EQ(afterReset->y, 0);
}

}  // namespace
