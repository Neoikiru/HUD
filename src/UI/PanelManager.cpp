#include "UI/PanelManager.hpp"

#include <algorithm>

#include "Core/SharedState.hpp"

namespace UI {

PanelManager::PanelManager(std::shared_ptr<Rendering::SpatialUIManager> uiManager, bool headless)
    : m_uiManager(std::move(uiManager)), m_headless(headless) {}

PanelManager::~PanelManager() { DestroyAll(); }

PanelId PanelManager::Spawn(std::unique_ptr<SpatialPanel> panel, const std::string& registeredTypeId) {
    if (!panel) return kInvalidPanelId;

    PanelId id = m_nextId++;
    panel->SetPanelId(id);
    panel->SetOwnerManager(this);
    if (!registeredTypeId.empty()) {
        panel->SetRegisteredTypeId(registeredTypeId);
    }

    m_pendingSpawn.push_back(std::move(panel));
    return id;
}

void PanelManager::Destroy(PanelId id) {
    if (id == kInvalidPanelId) return;
    if (std::find(m_pendingDestroy.begin(), m_pendingDestroy.end(), id) == m_pendingDestroy.end()) {
        m_pendingDestroy.push_back(id);
    }
}

void PanelManager::FlushPending() {
    // 1. Process pending destroys first so their Atlas slots become available for pending spawns
    if (!m_pendingDestroy.empty()) {
        auto destroyQueue = std::move(m_pendingDestroy);
        m_pendingDestroy.clear();

        for (PanelId id : destroyQueue) {
            auto removeFrom = [id](std::vector<std::unique_ptr<SpatialPanel>>& list) {
                for (auto it = list.begin(); it != list.end(); ++it) {
                    if ((*it)->GetPanelId() == id) {
                        (*it)->Destroy();
                        list.erase(it);
                        return true;
                    }
                }
                return false;
            };

            if (!removeFrom(m_activePanels)) {
                removeFrom(m_pendingSpawn);
            }
        }
    }

    // 2. Initialize and activate pending spawns
    if (!m_pendingSpawn.empty()) {
        auto spawnQueue = std::move(m_pendingSpawn);
        m_pendingSpawn.clear();

        for (auto& panel : spawnQueue) {
            if (!m_headless) {
                panel->Init();
            }
            m_activePanels.push_back(std::move(panel));
        }
    }
}

PanelBuilder PanelManager::Build(std::string name, int pixelWidth, int pixelHeight) {
    return PanelBuilder(*this, std::move(name), pixelWidth, pixelHeight);
}

SpatialPanel* PanelManager::FindById(PanelId id) const {
    for (const auto& panel : m_activePanels) {
        if (panel->GetPanelId() == id) return panel.get();
    }
    for (const auto& panel : m_pendingSpawn) {
        if (panel->GetPanelId() == id) return panel.get();
    }
    return nullptr;
}

SpatialPanel* PanelManager::FindByTypeId(const std::string& typeId) const {
    if (typeId.empty()) return nullptr;
    for (const auto& panel : m_activePanels) {
        if (panel->GetRegisteredTypeId() == typeId) return panel.get();
    }
    for (const auto& panel : m_pendingSpawn) {
        if (panel->GetRegisteredTypeId() == typeId) return panel.get();
    }
    return nullptr;
}

void PanelManager::UpdateAll(float deltaTime) {
    FlushPending();
    for (auto& panel : m_activePanels) {
        panel->Update(deltaTime);
    }
    FlushPending();
}

void PanelManager::RenderAll(const glm::mat4& worldMVP, const glm::mat4& bodyMVP, const glm::mat4& hudMVP) {
    // Pass A: 3D depth-tested World and Body panels
    for (auto& panel : m_activePanels) {
        if (!panel->isVisible()) continue;
        if (panel->getLockMode() == LockMode::World) {
            panel->Render(worldMVP);
        } else if (panel->getLockMode() == LockMode::Body) {
            panel->Render(bodyMVP);
        }
    }

    // Pass B: Head-locked HUD overlays always render last, on top of 3D space
    for (auto& panel : m_activePanels) {
        if (!panel->isVisible()) continue;
        if (panel->getLockMode() == LockMode::Head) {
            panel->Render(hudMVP);
        }
    }
}

void PanelManager::DestroyAll() {
    for (auto& panel : m_activePanels) {
        panel->Destroy();
    }
    m_activePanels.clear();
    for (auto& panel : m_pendingSpawn) {
        panel->Destroy();
    }
    m_pendingSpawn.clear();
    m_pendingDestroy.clear();
}

bool PanelManager::TransitionLockMode(PanelId id, LockMode targetMode, const glm::vec3& slamPos,
                                      const glm::quat& headRot, const glm::quat& bodyYawRot,
                                      const glm::vec3& headDockPos, const glm::vec3& headDockScale) {
    SpatialPanel* panel = FindById(id);
    if (!panel) return false;

    LockMode currentMode = panel->getLockMode();
    if (currentMode == targetMode) return true;

    // 1. Convert current transform into canonical world space
    glm::vec3 worldPos = panel->transform.position;
    glm::quat worldRot = panel->transform.rotation;

    if (currentMode == LockMode::Body) {
        worldPos = slamPos + (bodyYawRot * panel->transform.position);
        worldRot = glm::normalize(bodyYawRot * panel->transform.rotation);
    } else if (currentMode == LockMode::Head) {
        worldPos = slamPos + (headRot * glm::vec3(0.0f, 0.0f, -1.2f));
        worldRot = glm::normalize(headRot);
        if (panel->HasSaved3DScale()) {
            panel->transform.scale = panel->GetSaved3DScale();
        }
    }

    // 2. Convert canonical world space into target frame
    if (targetMode == LockMode::World) {
        panel->transform.position = worldPos;
        panel->transform.rotation = worldRot;
    } else if (targetMode == LockMode::Body) {
        glm::quat invBody = glm::inverse(bodyYawRot);
        panel->transform.position = invBody * (worldPos - slamPos);
        panel->transform.rotation = glm::normalize(invBody * worldRot);
    } else if (targetMode == LockMode::Head) {
        if (currentMode != LockMode::Head) {
            panel->Save3DScale(panel->transform.scale);
        }
        panel->transform.position = headDockPos;
        panel->transform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        panel->transform.scale = headDockScale;
    }

    panel->setLockMode(targetMode);
    return true;
}

bool PanelManager::ToggleWorldBodyLock(PanelId id) {
    SpatialPanel* panel = FindById(id);
    if (!panel || !m_state) return false;

    LockMode target = (panel->getLockMode() == LockMode::World) ? LockMode::Body : LockMode::World;
    glm::vec3 slamPos{0.0f};
    glm::quat headRot{1.0f, 0.0f, 0.0f, 0.0f};
    {
        std::lock_guard lock(m_state->slamMtx);
        slamPos = m_state->slamPosition;
    }
    {
        std::lock_guard lock(m_state->imuMutex);
        headRot = m_state->headRotation;
    }
    return TransitionLockMode(id, target, slamPos, headRot);
}

// --- PanelBuilder ---

PanelBuilder::PanelBuilder(PanelManager& manager, std::string name, int pixelWidth, int pixelHeight)
    : m_manager(manager),
      m_panel(std::make_unique<SpatialPanel>(manager.GetUIManager(), std::move(name), pixelWidth, pixelHeight)) {
    m_panel->setVisible(true);
}

PanelBuilder& PanelBuilder::Lock(LockMode mode) {
    m_panel->setLockMode(mode);
    return *this;
}

PanelBuilder& PanelBuilder::At(const glm::vec3& position) {
    m_panel->transform.position = position;
    return *this;
}

PanelBuilder& PanelBuilder::Rotate(const glm::quat& rotation) {
    m_panel->transform.rotation = rotation;
    return *this;
}

PanelBuilder& PanelBuilder::Scale(const glm::vec3& scale) {
    m_panel->transform.scale = scale;
    return *this;
}

PanelBuilder& PanelBuilder::Visible(bool visible) {
    m_panel->setVisible(visible);
    return *this;
}

PanelBuilder& PanelBuilder::AddWidget(std::shared_ptr<IWidget> widget) {
    m_panel->AddWidget(std::move(widget));
    return *this;
}

PanelBuilder& PanelBuilder::AddHeader(const std::string& title) {
    m_panel->AddHeader(title);
    return *this;
}

PanelBuilder& PanelBuilder::AddText(const std::string& text, float fontScale) {
    m_panel->AddText(text, fontScale);
    return *this;
}

PanelBuilder& PanelBuilder::AddDynamicText(std::function<std::string()> fetcher) {
    m_panel->AddDynamicText(std::move(fetcher));
    return *this;
}

PanelBuilder& PanelBuilder::AddButton(const std::string& label, std::function<void()> onClick, ImVec2 size) {
    m_panel->AddButton(label, std::move(onClick), size);
    return *this;
}

PanelBuilder& PanelBuilder::AddToggle(const std::string& label, bool* valuePtr, std::function<void(bool)> onChanged) {
    m_panel->AddToggle(label, valuePtr, std::move(onChanged));
    return *this;
}

PanelBuilder& PanelBuilder::AddSlider(const std::string& label, float* valuePtr, float minVal, float maxVal,
                                      std::function<void(float)> onChanged) {
    m_panel->AddSlider(label, valuePtr, minVal, maxVal, std::move(onChanged));
    return *this;
}

PanelBuilder& PanelBuilder::AddSeparator() {
    m_panel->AddSeparator();
    return *this;
}

PanelBuilder& PanelBuilder::AddRow(std::vector<std::shared_ptr<IWidget>> children) {
    m_panel->AddRow(std::move(children));
    return *this;
}

PanelBuilder& PanelBuilder::AddCollapsible(const std::string& title, bool expandedByDefault,
                                           std::vector<std::shared_ptr<IWidget>> children) {
    m_panel->AddCollapsible(title, expandedByDefault, std::move(children));
    return *this;
}

PanelBuilder& PanelBuilder::AddCloseButton(const std::string& label) {
    m_panel->AddCloseButton(label);
    return *this;
}

PanelId PanelBuilder::Spawn(const std::string& registeredTypeId) {
    return m_manager.Spawn(std::move(m_panel), registeredTypeId);
}

}  // namespace UI
