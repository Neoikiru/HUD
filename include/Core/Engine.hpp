#pragma once
#include <memory>
#include <vector>

#include "Core/AppConfig.hpp"
#include "Core/HomeAssistantClient.hpp"
#include "Core/IActionButton.hpp"
#include "Core/ISensorBackend.hpp"
#include "Core/InteractionBridge.hpp"
#include "Core/SharedState.hpp"
#include "Rendering/ARCamera.hpp"
#include "Rendering/DisplayManager.hpp"
#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelManager.hpp"
#include "UI/SpatialObject.hpp"

namespace Core {

class Engine {
   public:
    explicit Engine(std::shared_ptr<SharedState> state = std::make_shared<SharedState>());
    ~Engine();

    void Initialize(const AppConfig& config, std::unique_ptr<IActionButton> actionButton,
                    std::unique_ptr<ISensorBackend> sensorBackend);
    void Run();

   private:
    void HandleInput();
    void Update(double dt);
    void Render();

    bool m_isRunning;

    // Modules
    std::shared_ptr<SharedState> m_state;
    Rendering::DisplayManager m_display;
    std::unique_ptr<ISensorBackend> m_sensorBackend;
    std::unique_ptr<IActionButton> m_actionButton;

    SDL_Texture* m_cameraTexture = nullptr;
    std::vector<uint32_t> m_conversionBuffer;

    Rendering::ARCamera m_arCamera;
    std::vector<std::unique_ptr<UI::SpatialObject>> m_objects;
    std::unique_ptr<UI::PanelManager> m_panelManager;
    UI::PanelContext m_panelContext;

    std::shared_ptr<Rendering::SpatialUIManager> m_uiManager;

    std::unique_ptr<InteractionBridge> m_interactionBridge;
    std::unique_ptr<HomeAssistantClient> m_haClient;
};

}  // namespace Core
