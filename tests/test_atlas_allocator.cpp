#include <gtest/gtest.h>

#include "Rendering/AtlasAllocator.hpp"

namespace {

bool RectsOverlap(const Rendering::AtlasRect& a, const Rendering::AtlasRect& b) {
    return a.x < b.x + b.width && a.x + a.width > b.x && a.y < b.y + b.height && a.y + a.height > b.y;
}

TEST(AtlasAllocatorTest, PacksNonOverlappingRects) {
    Rendering::AtlasAllocator alloc(1000);

    auto r1 = alloc.Allocate(600, 400);
    auto r2 = alloc.Allocate(400, 300);
    auto r3 = alloc.Allocate(200, 250);

    ASSERT_TRUE(r1.has_value());
    ASSERT_TRUE(r2.has_value());
    ASSERT_TRUE(r3.has_value());

    EXPECT_FALSE(RectsOverlap(*r1, *r2));
    EXPECT_FALSE(RectsOverlap(*r1, *r3));
    EXPECT_FALSE(RectsOverlap(*r2, *r3));
    EXPECT_EQ(alloc.GetAllocatedCount(), 3u);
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

TEST(AtlasAllocatorTest, FreesAndCoalescesFullAtlas) {
    Rendering::AtlasAllocator alloc(1000);

    auto q1 = alloc.Allocate(500, 500);
    auto q2 = alloc.Allocate(500, 500);
    auto q3 = alloc.Allocate(500, 500);
    auto q4 = alloc.Allocate(500, 500);
    ASSERT_TRUE(q1 && q2 && q3 && q4);
    EXPECT_FALSE(alloc.Allocate(10, 10).has_value());

    EXPECT_TRUE(alloc.Free(q1->handle));
    EXPECT_TRUE(alloc.Free(q2->handle));
    EXPECT_TRUE(alloc.Free(q3->handle));
    EXPECT_TRUE(alloc.Free(q4->handle));
    EXPECT_FALSE(alloc.Free(q4->handle));  // Double-free returns false
    EXPECT_EQ(alloc.GetAllocatedCount(), 0u);

    // After coalescing all 4 quadrants, a full 1000x1000 allocation must succeed
    auto full = alloc.Allocate(1000, 1000);
    ASSERT_TRUE(full.has_value());
    EXPECT_EQ(full->x, 0);
    EXPECT_EQ(full->y, 0);
}

TEST(AtlasAllocatorTest, RepeatedSpawnAndDestroyNeverLeaksSpace) {
    Rendering::AtlasAllocator alloc(1024);

    for (int i = 0; i < 100; ++i) {
        auto r = alloc.Allocate(512, 512);
        ASSERT_TRUE(r.has_value()) << "Failed at iteration " << i;
        EXPECT_TRUE(alloc.Free(r->handle));
    }
    EXPECT_EQ(alloc.GetAllocatedCount(), 0u);
}

}  // namespace
