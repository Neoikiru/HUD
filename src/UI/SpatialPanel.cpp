#include "UI/SpatialPanel.hpp"

#include <imgui.h>

#include "UI/PanelManager.hpp"

namespace UI {
SpatialPanel::SpatialPanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, std::string panelName,
                           int pixelWidth, int pixelHeight)
    : m_uiManager(uiManager), m_panelName(std::move(panelName)) {
    m_panelSize = ImVec2((float)pixelWidth, (float)pixelHeight);

    // Claim space on Master Atlas
    Rendering::AtlasRect slot = m_uiManager->AllocateAtlasSlot(pixelWidth, pixelHeight);
    m_atlasHandle = slot.handle;
    m_atlasPos = ImVec2(static_cast<float>(slot.x), static_cast<float>(slot.y));
}

void SpatialPanel::Init() { BuildQuad(); }

void SpatialPanel::BuildQuad() {
    int atlasSize = m_uiManager->GetAtlasSize();

    // Convert pixels to UV coordinates (0.0 to 1.0)
    float uLeft = m_atlasPos.x / atlasSize;
    float uRight = (m_atlasPos.x + m_panelSize.x) / atlasSize;
    float vTop = 1.0f - (m_atlasPos.y / atlasSize);
    float vBottom = 1.0f - ((m_atlasPos.y + m_panelSize.y) / atlasSize);

    float vertices[] = {
        // Positions            // UVs (Cropped from the Atlas!)
        -1.0f, 1.0f,  0.0f, uLeft,  vTop,     // Top-Left
        -1.0f, -1.0f, 0.0f, uLeft,  vBottom,  // Bottom-Left
        1.0f,  -1.0f, 0.0f, uRight, vBottom,  // Bottom-Right
        1.0f,  1.0f,  0.0f, uRight, vTop      // Top-Right
    };
    unsigned int indices[] = {0, 1, 2, 0, 2, 3};

    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);

    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void SpatialPanel::Update(float deltaTime) {
    (void)deltaTime;
    if (!m_isVisible) return;

    // Styling v2
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);        // Smooth curved window edges
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);          // Curved buttons
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10, 15));  // Give elements breathing room

    // Smoked glass background for 3D panels; constant high-opacity background for Head-locked HUD
    float bgAlpha = (m_lockMode == LockMode::Head) ? 0.95f : 0.70f;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.05f, 0.08f, 0.12f, bgAlpha));
    // Neon Cyan buttons
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.4f, 0.5f, 0.8f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.7f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 1.0f, 1.0f, 1.0f));  // Flash white/cyan on pinch

    // Constrain ImGui window strictly inside its claimed Atlas slot
    ImGui::SetNextWindowPos(m_atlasPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(m_panelSize, ImGuiCond_Always);

    std::string imguiWindowId =
        (m_panelId != kInvalidPanelId) ? (m_panelName + "##panel_" + std::to_string(m_panelId)) : m_panelName;

    if (ImGui::Begin(imguiWindowId.c_str(), nullptr, flags)) {
        // Tell every attached widget to render itself
        for (auto& widget : m_widgets) {
            if (widget->isVisible) {
                widget->Draw();
            }
        }
    }

    // RENDER THE LASER CURSOR
    // We use ImGuiHoveredFlags_AllowWhenBlockedByActiveItem so the cursor
    // Still draws even if you are hovering over a button!
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)) {
        ImVec2 mousePos = ImGui::GetMousePos();

        // Draw a glowing Cyan dot on the Foreground Draw List (so it draws OVER text/buttons)
        ImGui::GetForegroundDrawList()->AddCircleFilled(mousePos,
                                                        6.0f,                       // 6-pixel radius
                                                        IM_COL32(0, 255, 255, 200)  // Cyan with slight transparency
        );
    }

    ImGui::End();

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(4);
}

void SpatialPanel::Render(const glm::mat4& viewProjectionMatrix) {
    if (!m_isVisible) return;

    glUseProgram(m_uiManager->GetPanelShaderProgram());

    glm::mat4 mvp = viewProjectionMatrix * transform.GetModelMatrix();
    glUniformMatrix4fv(m_uiManager->GetPanelMvpLocation(), 1, GL_FALSE, &mvp[0][0]);

    if (m_lockMode == LockMode::Head) {
        glDisable(GL_DEPTH_TEST);
    } else {
        glEnable(GL_DEPTH_TEST);
    }
    glDepthMask(GL_FALSE);  // Glass shouldn't occlude things behind it
    glDisable(GL_CULL_FACE);

    // Pre multiplied alpha blending for the FBO texture!
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    // Bind the Atlas Texture
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(m_VAO);
    glBindTexture(GL_TEXTURE_2D, m_uiManager->GetAtlasTextureID());

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
}

void SpatialPanel::Destroy() {
    if (m_VAO) {
        glDeleteVertexArrays(1, &m_VAO);
        m_VAO = 0;
    }
    if (m_VBO) {
        glDeleteBuffers(1, &m_VBO);
        m_VBO = 0;
    }
    if (m_EBO) {
        glDeleteBuffers(1, &m_EBO);
        m_EBO = 0;
    }
    if (m_uiManager && m_atlasHandle != Rendering::kInvalidAtlasHandle) {
        m_uiManager->FreeAtlasSlot(m_atlasHandle);
        m_atlasHandle = Rendering::kInvalidAtlasHandle;
    }
}

void SpatialPanel::AddCloseButton(const std::string& label) {
    AddButton(label, [this]() { RequestClose(); });
}

void SpatialPanel::AddLockToggle() {
    class LockToggleWidget : public IWidget {
       public:
        explicit LockToggleWidget(SpatialPanel* panel) : m_panel(panel) {}
        void Draw() override {
            bool isBody = (m_panel->getLockMode() == LockMode::Body);
            std::string label = isBody ? "Mode: BODY (Follow)" : "Mode: WORLD (Anchor)";
            if (isBody) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.45f, 0.70f, 0.90f));
            }
            if (ImGui::Button(label.c_str(), ImVec2(-1.0f, 56.0f))) {
                m_panel->ToggleWorldBodyLock();
            }
            if (isBody) {
                ImGui::PopStyleColor();
            }
        }

       private:
        SpatialPanel* m_panel;
    };
    AddWidget(std::make_shared<LockToggleWidget>(this));
}

void SpatialPanel::RequestClose() {
    if (m_ownerManager && m_panelId != kInvalidPanelId) {
        m_ownerManager->Destroy(m_panelId);
    }
}

void SpatialPanel::ToggleWorldBodyLock() {
    if (m_ownerManager && m_panelId != kInvalidPanelId) {
        m_ownerManager->ToggleWorldBodyLock(m_panelId);
    }
}
}  // namespace UI
