#include <gtest/gtest.h>
#include <imgui.h>

#include <memory>
#include <vector>

#include "Core/InteractionBridge.hpp"
#include "Core/SharedState.hpp"
#include "Rendering/SpatialUIManager.hpp"
#include "UI/SpatialPanel.hpp"

namespace {

class InteractionBridgeTest : public ::testing::Test {
   protected:
    void SetUp() override {
        IMGUI_CHECKVERSION();
        m_ctx = ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(2048.0f, 2048.0f);
        m_uiManager = std::make_shared<Rendering::SpatialUIManager>(2048);
        m_state = std::make_shared<Core::SharedState>();
    }

    void TearDown() override {
        m_windows.clear();
        m_uiManager.reset();
        if (m_ctx) {
            ImGui::DestroyContext(m_ctx);
            m_ctx = nullptr;
        }
    }

    ImGuiContext* m_ctx = nullptr;
    std::shared_ptr<Rendering::SpatialUIManager> m_uiManager;
    std::shared_ptr<Core::SharedState> m_state;
    std::vector<std::unique_ptr<UI::SpatialObject>> m_windows;
    Core::InteractionBridge m_bridge;
};

TEST_F(InteractionBridgeTest, HitsPanelCenterAndMapsToAtlasPixels) {
    auto panel = std::make_unique<UI::SpatialPanel>(m_uiManager, "TestPanel", 400, 200);
    panel->transform.position = glm::vec3(0.0f, 0.0f, -1.0f);
    panel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    panel->setVisible(true);
    m_windows.push_back(std::move(panel));

    m_state->isPointerActive = true;
    m_state->worldPointer = glm::vec3(0.0f, 0.0f, -0.5f);
    m_state->isPinching.store(true);

    EXPECT_TRUE(m_bridge.Update(m_state, m_windows));

    // Process queued ImGui events by starting a dummy frame? No—just check event queue or NewFrame
    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ImGui::NewFrame();
    EXPECT_NEAR(io.MousePos.x, 200.0f, 1e-2f);
    EXPECT_NEAR(io.MousePos.y, 100.0f, 1e-2f);
    EXPECT_TRUE(io.MouseDown[0]);
    ImGui::EndFrame();
}

TEST_F(InteractionBridgeTest, SelectsClosestPanelWhenOverlapping) {
    // Far panel allocated first at atlas (0, 0), size 400x200
    auto farPanel = std::make_unique<UI::SpatialPanel>(m_uiManager, "FarPanel", 400, 200);
    farPanel->transform.position = glm::vec3(0.0f, 0.0f, -2.0f);
    farPanel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    farPanel->setVisible(true);
    m_windows.push_back(std::move(farPanel));

    // Near panel allocated second at atlas (400, 0), size 400x200
    auto nearPanel = std::make_unique<UI::SpatialPanel>(m_uiManager, "NearPanel", 400, 200);
    nearPanel->transform.position = glm::vec3(0.0f, 0.0f, -1.0f);
    nearPanel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    nearPanel->setVisible(true);
    m_windows.push_back(std::move(nearPanel));

    m_state->isPointerActive = true;
    m_state->worldPointer = glm::vec3(0.0f, 0.0f, -0.5f);
    m_state->isPinching.store(false);

    EXPECT_TRUE(m_bridge.Update(m_state, m_windows));

    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ImGui::NewFrame();
    // Should hit nearPanel center at x = 400 + 200 = 600, NOT farPanel center (200)
    EXPECT_NEAR(io.MousePos.x, 600.0f, 1e-2f);
    EXPECT_NEAR(io.MousePos.y, 100.0f, 1e-2f);
    ImGui::EndFrame();
}

TEST_F(InteractionBridgeTest, ReleasesMouseWhenPointerBecomesInactive) {
    auto panel = std::make_unique<UI::SpatialPanel>(m_uiManager, "Panel", 400, 200);
    panel->transform.position = glm::vec3(0.0f, 0.0f, -1.0f);
    panel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    panel->setVisible(true);
    m_windows.push_back(std::move(panel));

    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);

    // Frame 1: pinching on panel
    m_state->isPointerActive = true;
    m_state->worldPointer = glm::vec3(0.0f, 0.0f, -0.5f);
    m_state->isPinching.store(true);
    EXPECT_TRUE(m_bridge.Update(m_state, m_windows));
    ImGui::NewFrame();
    EXPECT_TRUE(io.MouseDown[0]);
    ImGui::EndFrame();

    // Frame 2: pointer lost -> mouse button must be released
    m_state->isPointerActive = false;
    EXPECT_FALSE(m_bridge.Update(m_state, m_windows));
    ImGui::NewFrame();
    EXPECT_FALSE(io.MouseDown[0]);
    ImGui::EndFrame();
}

TEST_F(InteractionBridgeTest, HitsBodyLockedPanelAfterSlamTranslation) {
    auto bodyPanel = std::make_unique<UI::SpatialPanel>(m_uiManager, "BodyPanel", 400, 200);
    bodyPanel->transform.position = glm::vec3(0.0f, 0.0f, -1.0f);
    bodyPanel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    bodyPanel->setLockMode(UI::LockMode::Body);
    bodyPanel->setVisible(true);
    m_windows.push_back(std::move(bodyPanel));

    // User walked 5 meters away from world origin
    m_state->slamPosition = glm::vec3(5.0f, 1.0f, 3.0f);
    m_state->isPointerActive = true;
    m_state->worldPointer = m_state->slamPosition + glm::vec3(0.0f, 0.0f, -0.5f);
    m_state->isPinching.store(true);

    EXPECT_TRUE(m_bridge.Update(m_state, m_windows));

    ImGuiIO& io = ImGui::GetIO();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ImGui::NewFrame();
    EXPECT_NEAR(io.MousePos.x, 200.0f, 1e-2f);
    EXPECT_NEAR(io.MousePos.y, 100.0f, 1e-2f);
    EXPECT_TRUE(io.MouseDown[0]);
    ImGui::EndFrame();
}

TEST_F(InteractionBridgeTest, IgnoresHeadLockedPanelsIn3DRaycast) {
    auto headPanel = std::make_unique<UI::SpatialPanel>(m_uiManager, "HeadPanel", 400, 200);
    headPanel->transform.position = glm::vec3(0.0f, 0.0f, -1.0f);
    headPanel->transform.scale = glm::vec3(0.5f, 0.5f, 1.0f);
    headPanel->setLockMode(UI::LockMode::Head);
    headPanel->setVisible(true);
    m_windows.push_back(std::move(headPanel));

    m_state->isPointerActive = true;
    m_state->worldPointer = glm::vec3(0.0f, 0.0f, -0.5f);

    EXPECT_FALSE(m_bridge.Update(m_state, m_windows));
}

}  // namespace
