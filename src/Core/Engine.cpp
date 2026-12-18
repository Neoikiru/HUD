#include "Core/Engine.hpp"

#include <SDL3/SDL.h>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl3.h>
#include <imgui.h>

#include <cstring>
#include <iomanip>
#include <sstream>

#include "Core/ThreadUtils.hpp"
#include "UI/DemoCube.hpp"
#include "UI/HandVisualizer.hpp"
#include "UI/PanelRegistry.hpp"
#include "UI/SpatialPanel.hpp"

namespace Core {
Engine::Engine(std::shared_ptr<SharedState> state)
    : m_isRunning(false), m_state(state ? std::move(state) : std::make_shared<SharedState>()) {}

Engine::~Engine() {
    if (m_sensorBackend) m_sensorBackend->Stop();
    if (m_cameraTexture) SDL_DestroyTexture(m_cameraTexture);

    if (m_panelManager) m_panelManager->DestroyAll();
    for (auto& obj : m_objects) {
        obj->Destroy();
    }

    if (m_uiManager) m_uiManager->Shutdown();
    m_display.Shutdown();
    SDL_Quit();
}

void Engine::Initialize(const AppConfig& config, std::unique_ptr<IActionButton> actionButton,
                        std::unique_ptr<ISensorBackend> sensorBackend) {
    ThreadUtils::SetThreadName("Engine");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Engine] SDL Init Failed: %s", SDL_GetError());
        return;
    }

    Rendering::DisplayConfig dispConfig;
    dispConfig.width = config.windowWidth;
    dispConfig.height = config.windowHeight;
    dispConfig.renderWidth = config.renderWidth;
    dispConfig.renderHeight = config.renderHeight;
    dispConfig.fullscreen = config.fullscreen;
    if (!m_display.Init(dispConfig)) {
        return;
    }

    m_interactionBridge = std::make_unique<InteractionBridge>();
    m_haClient = std::make_unique<HomeAssistantClient>(config.homeAssistant);

    m_uiManager = std::make_shared<Rendering::SpatialUIManager>();
    m_uiManager->Init(m_display.GetWindow(), m_display.GetContext());

    m_actionButton = std::move(actionButton);
    m_sensorBackend = std::move(sensorBackend);
    if (m_sensorBackend) {
        m_sensorBackend->Start();
    }

    float projWidth = static_cast<float>(config.renderWidth > 0 ? config.renderWidth : config.windowWidth);
    float projHeight = static_cast<float>(config.renderHeight > 0 ? config.renderHeight : config.windowHeight);
    m_arCamera.Init(m_state, config.displayCalib, config.ergonomicTrim, projWidth, projHeight);

    // Initialize scene objects
    auto demoCube = std::make_unique<UI::DemoCube>();
    demoCube->Init();
    demoCube->setVisible(true);
    demoCube->setLockMode(UI::LockMode::World);
    m_objects.push_back(std::move(demoCube));

    auto handVisualizer = std::make_unique<UI::HandVisualizer>(m_state);
    handVisualizer->Init();
    handVisualizer->setVisible(true);
    handVisualizer->setLockMode(UI::LockMode::World);
    m_objects.push_back(std::move(handVisualizer));

    // Initialize dynamic panel manager & context
    m_panelManager = std::make_unique<UI::PanelManager>(m_uiManager);
    m_panelManager->SetSharedState(m_state);
    m_panelContext.state = m_state;
    m_panelContext.haClient = m_haClient.get();
    m_panelContext.panelManager = m_panelManager.get();

    // 1. Default Head-locked compact HUD status strip (glued to top of display)
    m_panelManager->Build("HUD Status", 340, 64)
        .Lock(UI::LockMode::Head)
        .At(glm::vec3(0.0f, 0.84f, 0.0f))
        .Scale(glm::vec3(0.95f, 0.14f, 1.0f))
        .AddDynamicText([this]() {
            double dt = m_state->frameTime.load();
            int fps = (dt > 0.0) ? static_cast<int>(1.0 / dt) : 0;
            size_t count = m_panelManager ? m_panelManager->GetActiveCount() : 0;
            bool pinch = m_state->isPinching.load();
            return std::to_string(fps) + " FPS  P:" + std::to_string(count) + (pinch ? " [PINCH]" : "");
        })
        .Spawn("hud_status");

    // 2. Default Body-locked collapsible Launcher Panel positioned off to the left
    auto launcherBuilder = m_panelManager->Build("HUD Launcher", 420, 480);
    launcherBuilder.Lock(UI::LockMode::Body)
        .At(glm::vec3(-0.48f, -0.05f, -1.25f))
        .Rotate(glm::angleAxis(glm::radians(22.0f), glm::vec3(0.0f, 1.0f, 0.0f)))
        .Scale(glm::vec3(0.24f, 0.28f, 1.0f))
        .AddHeader("Launcher");

    auto groupedPanels = UI::PanelRegistry::Instance().GetByCategory();
    bool expandFirst = true;
    for (const auto& [category, entries] : groupedPanels) {
        std::vector<std::shared_ptr<UI::IWidget>> catButtons;
        for (const UI::PanelEntry* entry : entries) {
            std::string panelId = entry->meta.id;
            std::string label = entry->meta.title;
            catButtons.push_back(std::make_shared<UI::ButtonWidget>(label, [this, panelId]() {
                UI::PanelRegistry::Instance().SpawnOrToggle(panelId, *m_panelManager, m_panelContext);
            }));
        }
        launcherBuilder.AddCollapsible(category, expandFirst, std::move(catButtons));
        expandFirst = false;
    }
    launcherBuilder.Spawn("launcher");

    // Flush initial panels immediately so they are ready on frame 1
    m_panelManager->FlushPending();

#ifdef HUD_PLATFORM_RPI5
    ThreadUtils::PinThreadToCore(0);
    SDL_Log("[Engine] Engine Initialized. Main Thread on Core 0.");
#else
    SDL_Log("[Engine] Engine Initialized (Desktop Mode).");
#endif

    m_isRunning = true;
}

void Engine::Run() {
    uint64_t perfFreq = SDL_GetPerformanceFrequency();
    uint64_t lastCounter = SDL_GetPerformanceCounter();

    while (m_isRunning) {
        uint64_t currentCounter = SDL_GetPerformanceCounter();
        double dt = static_cast<double>(currentCounter - lastCounter) / static_cast<double>(perfFreq);
        lastCounter = currentCounter;

        HandleInput();
        if (m_panelManager) {
            m_interactionBridge->Update(m_state, m_panelManager->GetActivePanels());
        }
        m_uiManager->BeginFrame();
        Update(dt);
        Render();
    }
}

void Engine::HandleInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // InteractionBridge is the sole source of ImGui pointer/pinch events (mapped to 2048x2048 Atlas).
        // Do not let SDL3 inject raw OS window mouse coordinates/clicks into ImGui.
        bool isMouseEvent = (event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                             event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_MOUSE_WHEEL);
        if (!isMouseEvent) {
            ImGui_ImplSDL3_ProcessEvent(&event);
        }
        if (m_actionButton) m_actionButton->ProcessEvent(event);
        if (m_sensorBackend) m_sensorBackend->ProcessEvent(event);
        if (event.type == SDL_EVENT_QUIT) m_isRunning = false;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) m_isRunning = false;
    }

    if (m_actionButton) {
        m_actionButton->Update();

        if (m_actionButton->IsDoubleTapped()) {
            SDL_Log("[Engine] Action: Double Tap!");
            m_arCamera.ResetCalibration();
        }
    }
}

void Engine::Update(double dt) {
    m_state->frameTime.store(dt);

    if (m_sensorBackend) {
        m_sensorBackend->Update(static_cast<float>(dt));
    }

    m_arCamera.Update();

    for (auto& obj : m_objects) {
        obj->Update(static_cast<float>(dt));
    }
    if (m_panelManager) {
        m_panelManager->UpdateAll(static_cast<float>(dt));
    }
}

void Engine::Render() {
    m_uiManager->EndFrame();
    m_display.BeginFrame();

    for (auto& obj : m_objects) {
        if (!obj->isVisible()) continue;
        switch (obj->getLockMode()) {
            case UI::LockMode::World:
                obj->Render(m_arCamera.GetWorldMVP());
                break;
            case UI::LockMode::Body:
                obj->Render(m_arCamera.GetBodyMVP());
                break;
            case UI::LockMode::Head:
                obj->Render(m_arCamera.GetHUDMVP());
                break;
        }
    }

    if (m_panelManager) {
        m_panelManager->RenderAll(m_arCamera.GetWorldMVP(), m_arCamera.GetBodyMVP(), m_arCamera.GetHUDMVP());
    }

    m_display.EndFrame();
}
}  // namespace Core
