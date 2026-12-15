#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>

#include "Core/HomeAssistantClient.hpp"
#include "UI/PanelRegistry.hpp"

namespace UI {

class LightingPanel : public SpatialPanel {
   public:
    static PanelMeta Meta() { return {"lighting", "Lighting", "Smart Home", /*singleton=*/true}; }

    LightingPanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, const PanelContext& ctx)
        : SpatialPanel(std::move(uiManager), "Lighting", 520, 360), m_ha(ctx.haClient) {
        transform.position = glm::vec3(0.55f, -0.05f, -1.30f);
        transform.scale = glm::vec3(0.30f, 0.21f, 1.0f);
        transform.rotation = glm::angleAxis(glm::radians(-22.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        setLockMode(LockMode::World);

        AddHeader("Lighting");
        AddButton("Toggle Lamp + WLED", [this]() { OnToggleLights(); });
        AddSlider("Brightness", &m_brightness, 0.0f, 100.0f, [this](float val) { OnBrightnessChanged(val); });
        AddSeparator();
        AddCloseButton("Close");
    }

   private:
    void OnToggleLights() {
        if (!m_ha) return;
        m_ha->CallService("switch", "toggle", R"({"entity_id": "switch.desk_lamp"})");
        m_ha->CallService("light", "toggle", R"({"entity_id": "light.wled"})");
    }

    void OnBrightnessChanged(float pct) {
        if (!m_ha) return;
        int bri = static_cast<int>((pct / 100.0f) * 255.0f);
        m_ha->CallService("light", "turn_on",
                          R"({"entity_id": "light.wled", "brightness": )" + std::to_string(bri) + "}");
    }

    float m_brightness = 80.0f;
    Core::HomeAssistantClient* m_ha = nullptr;
};

REGISTER_HUD_PANEL(LightingPanel);

}  // namespace UI
