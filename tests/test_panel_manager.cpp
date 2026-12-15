#include <gtest/gtest.h>

#include <memory>

#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelManager.hpp"

namespace {

TEST(PanelManagerTest, DeferredSpawnAndDestroyLifecycle) {
    auto uiManager = std::make_shared<Rendering::SpatialUIManager>(1024);
    UI::PanelManager mgr(uiManager, /*headless=*/true);

    UI::PanelId id = mgr.Build("Note", 400, 300)
                         .Lock(UI::LockMode::World)
                         .At({0.0f, 0.0f, -1.0f})
                         .AddHeader("Test Note")
                         .AddText("Hello")
                         .AddCloseButton()
                         .Spawn("quick_note");

    EXPECT_NE(id, UI::kInvalidPanelId);
    EXPECT_EQ(mgr.GetActiveCount(), 0u);
    EXPECT_EQ(mgr.GetPendingSpawnCount(), 1u);
    EXPECT_NE(mgr.FindById(id), nullptr);
    EXPECT_NE(mgr.FindByTypeId("quick_note"), nullptr);

    mgr.FlushPending();
    EXPECT_EQ(mgr.GetActiveCount(), 1u);
    EXPECT_EQ(mgr.GetPendingSpawnCount(), 0u);

    // Trigger close via panel's RequestClose() (same as Close button callback)
    mgr.FindById(id)->RequestClose();
    EXPECT_EQ(mgr.GetActiveCount(), 1u);  // Still alive until FlushPending()!

    mgr.FlushPending();
    EXPECT_EQ(mgr.GetActiveCount(), 0u);
    EXPECT_EQ(mgr.FindById(id), nullptr);
}

TEST(PanelManagerTest, RepeatedSpawnDestroyReusesAtlasSpace) {
    auto uiManager = std::make_shared<Rendering::SpatialUIManager>(1024);
    UI::PanelManager mgr(uiManager, /*headless=*/true);

    for (int i = 0; i < 50; ++i) {
        UI::PanelId id = mgr.Build("Temp", 512, 512).Spawn();
        mgr.FlushPending();
        ASSERT_EQ(mgr.GetActiveCount(), 1u);
        mgr.Destroy(id);
        mgr.FlushPending();
        ASSERT_EQ(mgr.GetActiveCount(), 0u);
    }
}

}  // namespace
