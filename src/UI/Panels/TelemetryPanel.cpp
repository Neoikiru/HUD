#include <memory>
#include <string>

#include "Core/SharedState.hpp"
#include "UI/PanelRegistry.hpp"

namespace UI {

class TelemetryPanel : public SpatialPanel {
   public:
    static PanelMeta Meta() { return {"telemetry", "Telemetry", "System", /*singleton=*/true}; }

    TelemetryPanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, const PanelContext& ctx)
        : SpatialPanel(std::move(uiManager), "Telemetry", 540, 380), m_state(ctx.state), m_manager(ctx.panelManager) {
        transform.position = glm::vec3(0.0f, 0.25f, -1.45f);
        transform.scale = glm::vec3(0.32f, 0.22f, 1.0f);
        setLockMode(LockMode::World);

        AddHeader("Project HUD Telemetry");
        AddDynamicText([this]() {
            double dt = m_state ? m_state->frameTime.load() : 0.0;
            double fps = (dt > 0.0) ? (1.0 / dt) : 0.0;
            uint64_t latency = m_state ? m_state->inferenceLatency.load() : 0;
            bool pinch = m_state ? m_state->isPinching.load() : false;
            size_t panels = m_manager ? m_manager->GetActiveCount() : 0;

            std::string text = "Engine FPS: " + std::to_string(static_cast<int>(fps)) + "\n";
            text += "AI Latency: " + std::to_string(latency) + " ms\n";
            text += "Pinch: " + std::string(pinch ? "[ACTIVE]" : "[OPEN]") + "\n";
            text += "Active Panels: " + std::to_string(panels);
            return text;
        });
        AddSeparator();
        AddCloseButton("Close");
    }

   private:
    std::shared_ptr<Core::SharedState> m_state;
    PanelManager* m_manager = nullptr;
};

REGISTER_HUD_PANEL(TelemetryPanel);

}  // namespace UI
