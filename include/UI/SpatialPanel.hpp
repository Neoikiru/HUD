#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelContext.hpp"
#include "UI/SpatialObject.hpp"
#include "UI/Widgets/ButtonWidget.hpp"
#include "UI/Widgets/CollapsibleWidget.hpp"
#include "UI/Widgets/DynamicTextWidget.hpp"
#include "UI/Widgets/IWidget.hpp"
#include "UI/Widgets/RowWidget.hpp"
#include "UI/Widgets/SeparatorWidget.hpp"
#include "UI/Widgets/SliderWidget.hpp"
#include "UI/Widgets/TextWidget.hpp"
#include "UI/Widgets/ToggleWidget.hpp"

namespace UI {

class SpatialPanel : public SpatialObject {
   public:
    SpatialPanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, std::string panelName, int pixelWidth,
                 int pixelHeight);

    void Init() override;

    void Update(float deltaTime) override;

    void Render(const glm::mat4& viewProjectionMatrix) override;

    void Destroy() override;

    void AddWidget(std::shared_ptr<IWidget> widget) { m_widgets.push_back(std::move(widget)); }

    // Convenient widget building-block helpers
    void AddHeader(const std::string& title) { AddWidget(std::make_shared<TextWidget>(title, 1.4f, true)); }
    void AddText(const std::string& text, float fontScale = 1.0f) {
        AddWidget(std::make_shared<TextWidget>(text, fontScale, false));
    }
    void AddDynamicText(std::function<std::string()> fetcher) {
        AddWidget(std::make_shared<DynamicTextWidget>(std::move(fetcher)));
    }
    void AddButton(const std::string& label, std::function<void()> onClick, ImVec2 size = ImVec2(-1.0f, 64.0f)) {
        AddWidget(std::make_shared<ButtonWidget>(label, std::move(onClick), "", size));
    }
    void AddToggle(const std::string& label, bool* valuePtr, std::function<void(bool)> onChanged = nullptr,
                   ImVec2 size = ImVec2(-1.0f, 64.0f)) {
        AddWidget(std::make_shared<ToggleWidget>(label, valuePtr, std::move(onChanged), size));
    }
    void AddSlider(const std::string& label, float* valuePtr, float minVal, float maxVal,
                   std::function<void(float)> onChanged = nullptr) {
        AddWidget(std::make_shared<SliderWidget>(label, valuePtr, minVal, maxVal, std::move(onChanged)));
    }
    void AddSeparator() { AddWidget(std::make_shared<SeparatorWidget>()); }
    void AddRow(std::vector<std::shared_ptr<IWidget>> children) {
        AddWidget(std::make_shared<RowWidget>(std::move(children)));
    }
    void AddCollapsible(const std::string& title, bool expandedByDefault,
                        std::vector<std::shared_ptr<IWidget>> children) {
        AddWidget(std::make_shared<CollapsibleWidget>(title, expandedByDefault, std::move(children)));
    }
    void AddCloseButton(const std::string& label = "Close");
    void AddLockToggle();

    void RequestClose();
    void ToggleWorldBodyLock();

    void Save3DScale(const glm::vec3& scale) {
        m_saved3DScale = scale;
        m_hasSaved3DScale = true;
    }
    bool HasSaved3DScale() const { return m_hasSaved3DScale; }
    glm::vec3 GetSaved3DScale() const { return m_saved3DScale; }

    void SetPanelId(PanelId id) { m_panelId = id; }
    PanelId GetPanelId() const { return m_panelId; }

    void SetOwnerManager(PanelManager* manager) { m_ownerManager = manager; }
    void SetRegisteredTypeId(std::string typeId) { m_registeredTypeId = std::move(typeId); }
    const std::string& GetRegisteredTypeId() const { return m_registeredTypeId; }
    const std::string& GetName() const { return m_panelName; }

    ImVec2 GetAtlasPos() const { return m_atlasPos; }
    ImVec2 GetPanelSize() const { return m_panelSize; }

   private:
    std::vector<std::shared_ptr<IWidget>> m_widgets;
    std::shared_ptr<Rendering::SpatialUIManager> m_uiManager;
    std::string m_panelName;
    std::string m_registeredTypeId;
    PanelId m_panelId = kInvalidPanelId;
    PanelManager* m_ownerManager = nullptr;
    glm::vec3 m_saved3DScale{0.3f, 0.2f, 1.0f};
    bool m_hasSaved3DScale = false;

    // UI sizing
    uint32_t m_atlasHandle = Rendering::kInvalidAtlasHandle;
    ImVec2 m_atlasPos;
    ImVec2 m_panelSize;

    // OpenGL quad
    unsigned int m_VAO = 0, m_VBO = 0, m_EBO = 0;

    void BuildQuad();
};

}  // namespace UI
