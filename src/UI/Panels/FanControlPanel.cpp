#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>

#include "Core/HomeAssistantClient.hpp"
#include "UI/PanelRegistry.hpp"

namespace UI {

class FanControlPanel : public SpatialPanel {
   public:
    static PanelMeta Meta() { return {"fan_control", "Fan Control", "Smart Home", /*singleton=*/true}; }

    FanControlPanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, const PanelContext& ctx)
        : SpatialPanel(std::move(uiManager), "Fan Control", 560, 420), m_ha(ctx.haClient) {
        transform.position = glm::vec3(-0.85f, -0.05f, -1.25f);
        transform.scale = glm::vec3(0.32f, 0.24f, 1.0f);
        transform.rotation = glm::angleAxis(glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        setLockMode(LockMode::World);

        AddHeader("Climate Control");
        AddToggle("Fan Power", &m_isOn, [this](bool on) { OnPowerChanged(on); });
        AddText("Preset Speed:");
        AddRow({
            std::make_shared<ButtonWidget>(
                "LOW", [this]() { SetSpeed("Low"); }, "", ImVec2(150.0f, 56.0f)),
            std::make_shared<ButtonWidget>(
                "MED", [this]() { SetSpeed("Medium"); }, "", ImVec2(150.0f, 56.0f)),
            std::make_shared<ButtonWidget>(
                "MAX", [this]() { SetSpeed("High"); }, "", ImVec2(150.0f, 56.0f)),
        });
        AddSeparator();
        AddCloseButton("Close");
    }

   private:
    void OnPowerChanged(bool on) {
        if (!m_ha) return;
        m_ha->CallService("fan", on ? "turn_on" : "turn_off", R"({"entity_id": "fan.fan_fan_control"})");
    }

    void SetSpeed(const std::string& preset) {
        if (!m_ha) return;
        m_isOn = true;
        m_ha->CallService("fan", "set_preset_mode",
                          R"({"entity_id": "fan.fan_fan_control", "preset_mode": ")" + preset + R"("})");
    }

    bool m_isOn = false;
    Core::HomeAssistantClient* m_ha = nullptr;
};

REGISTER_HUD_PANEL(FanControlPanel);

}  // namespace UI
