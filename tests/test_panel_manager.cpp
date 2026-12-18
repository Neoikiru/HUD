#include <gtest/gtest.h>

#include <memory>

#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelManager.hpp"
#include "UI/PanelRegistry.hpp"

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

TEST(PanelRegistryTest, AutoRegistersBuiltInPanelsAndTogglesSingletons) {
    const auto& registry = UI::PanelRegistry::Instance();
    EXPECT_NE(registry.Find("fan_control"), nullptr);
    EXPECT_NE(registry.Find("lighting"), nullptr);
    EXPECT_NE(registry.Find("telemetry"), nullptr);
    EXPECT_NE(registry.Find("quick_note"), nullptr);

    auto uiManager = std::make_shared<Rendering::SpatialUIManager>(2048);
    UI::PanelManager mgr(uiManager, /*headless=*/true);
    UI::PanelContext ctx{};
    ctx.panelManager = &mgr;

    // Singleton panel: first call spawns, second call toggles closed
    UI::PanelId fanId = registry.SpawnOrToggle("fan_control", mgr, ctx);
    EXPECT_NE(fanId, UI::kInvalidPanelId);
    mgr.FlushPending();
    EXPECT_EQ(mgr.GetActiveCount(), 1u);

    UI::PanelId toggled = registry.SpawnOrToggle("fan_control", mgr, ctx);
    EXPECT_EQ(toggled, UI::kInvalidPanelId);
    mgr.FlushPending();
    EXPECT_EQ(mgr.GetActiveCount(), 0u);

    // Multi-instance panel: spawns multiple distinct instances
    UI::PanelId n1 = registry.SpawnOrToggle("quick_note", mgr, ctx);
    UI::PanelId n2 = registry.SpawnOrToggle("quick_note", mgr, ctx);
    EXPECT_NE(n1, n2);
    mgr.FlushPending();
    EXPECT_EQ(mgr.GetActiveCount(), 2u);
}

TEST(PanelManagerTest, TransitionWorldBodyHeadPreservesPoseAndScale) {
    auto uiManager = std::make_shared<Rendering::SpatialUIManager>(1024);
    UI::PanelManager mgr(uiManager, /*headless=*/true);

    glm::vec3 origWorldPos(2.0f, 0.5f, -3.0f);
    glm::vec3 origScale(0.35f, 0.25f, 1.0f);
    glm::quat origRot = glm::angleAxis(glm::radians(20.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    UI::PanelId id = mgr.Build("Panel", 400, 300)
                         .Lock(UI::LockMode::World)
                         .At(origWorldPos)
                         .Rotate(origRot)
                         .Scale(origScale)
                         .Spawn();
    mgr.FlushPending();

    glm::vec3 slamPos(1.0f, 0.0f, -1.0f);
    glm::quat bodyYaw = glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::quat headRot = glm::angleAxis(glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    // World -> Body -> World round-trip must have zero jump
    ASSERT_TRUE(mgr.TransitionLockMode(id, UI::LockMode::Body, slamPos, headRot, bodyYaw));
    UI::SpatialPanel* p = mgr.FindById(id);
    EXPECT_EQ(p->getLockMode(), UI::LockMode::Body);
    glm::vec3 reconstructedWorld = slamPos + (bodyYaw * p->transform.position);
    EXPECT_NEAR(glm::distance(reconstructedWorld, origWorldPos), 0.0f, 1e-4f);

    ASSERT_TRUE(mgr.TransitionLockMode(id, UI::LockMode::World, slamPos, headRot, bodyYaw));
    EXPECT_EQ(p->getLockMode(), UI::LockMode::World);
    EXPECT_NEAR(glm::distance(p->transform.position, origWorldPos), 0.0f, 1e-4f);

    // World -> Head docks and saves scale; Head -> World pops out in front of gaze and restores scale
    ASSERT_TRUE(mgr.TransitionLockMode(id, UI::LockMode::Head, slamPos, headRot, bodyYaw));
    EXPECT_EQ(p->getLockMode(), UI::LockMode::Head);
    EXPECT_TRUE(p->HasSaved3DScale());

    ASSERT_TRUE(mgr.TransitionLockMode(id, UI::LockMode::World, slamPos, headRot, bodyYaw));
    EXPECT_EQ(p->getLockMode(), UI::LockMode::World);
    EXPECT_NEAR(glm::distance(p->transform.scale, origScale), 0.0f, 1e-4f);
    glm::vec3 expectedGazePos = slamPos + (headRot * glm::vec3(0.0f, 0.0f, -1.2f));
    EXPECT_NEAR(glm::distance(p->transform.position, expectedGazePos), 0.0f, 1e-4f);
}

}  // namespace
