#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>
#include <vector>

#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelContext.hpp"
#include "UI/SpatialPanel.hpp"

namespace UI {

class PanelBuilder;

// Owns all dynamic SpatialPanel instances by PanelId.
// Spawn() and Destroy() are deferred to FlushPending() so widget callbacks can safely
// open or close panels during Update() without invalidating iterators or deleting `this`.
class PanelManager {
   public:
    explicit PanelManager(std::shared_ptr<Rendering::SpatialUIManager> uiManager, bool headless = false);
    ~PanelManager();

    // Queue a panel for spawning; returns its assigned PanelId immediately.
    PanelId Spawn(std::unique_ptr<SpatialPanel> panel, const std::string& registeredTypeId = "");

    // Queue a panel for destruction at the next FlushPending() boundary.
    void Destroy(PanelId id);

    // Apply all pending destroys (freeing GL + Atlas space) and pending spawns (calling Init()).
    void FlushPending();

    // Fluent builder for ad-hoc inline panels.
    PanelBuilder Build(std::string name, int pixelWidth, int pixelHeight);

    // Lookups (searches both active and pending-spawn panels).
    SpatialPanel* FindById(PanelId id) const;
    SpatialPanel* FindByTypeId(const std::string& typeId) const;

    void UpdateAll(float deltaTime);
    void RenderAll(const glm::mat4& worldMVP, const glm::mat4& bodyMVP, const glm::mat4& hudMVP);
    void DestroyAll();

    const std::vector<std::unique_ptr<SpatialPanel>>& GetActivePanels() const { return m_activePanels; }
    size_t GetActiveCount() const { return m_activePanels.size(); }
    size_t GetPendingSpawnCount() const { return m_pendingSpawn.size(); }
    std::shared_ptr<Rendering::SpatialUIManager> GetUIManager() const { return m_uiManager; }

   private:
    std::shared_ptr<Rendering::SpatialUIManager> m_uiManager;
    bool m_headless = false;
    PanelId m_nextId = 1;

    std::vector<std::unique_ptr<SpatialPanel>> m_activePanels;
    std::vector<std::unique_ptr<SpatialPanel>> m_pendingSpawn;
    std::vector<PanelId> m_pendingDestroy;
};

class PanelBuilder {
   public:
    PanelBuilder(PanelManager& manager, std::string name, int pixelWidth, int pixelHeight);

    PanelBuilder& Lock(LockMode mode);
    PanelBuilder& At(const glm::vec3& position);
    PanelBuilder& Rotate(const glm::quat& rotation);
    PanelBuilder& Scale(const glm::vec3& scale);
    PanelBuilder& Visible(bool visible);

    PanelBuilder& AddWidget(std::shared_ptr<IWidget> widget);
    PanelBuilder& AddHeader(const std::string& title);
    PanelBuilder& AddText(const std::string& text, float fontScale = 1.0f);
    PanelBuilder& AddDynamicText(std::function<std::string()> fetcher);
    PanelBuilder& AddButton(const std::string& label, std::function<void()> onClick,
                            ImVec2 size = ImVec2(-1.0f, 64.0f));
    PanelBuilder& AddToggle(const std::string& label, bool* valuePtr, std::function<void(bool)> onChanged = nullptr);
    PanelBuilder& AddSlider(const std::string& label, float* valuePtr, float minVal, float maxVal,
                            std::function<void(float)> onChanged = nullptr);
    PanelBuilder& AddSeparator();
    PanelBuilder& AddRow(std::vector<std::shared_ptr<IWidget>> children);
    PanelBuilder& AddCollapsible(const std::string& title, bool expandedByDefault,
                                 std::vector<std::shared_ptr<IWidget>> children);
    PanelBuilder& AddCloseButton(const std::string& label = "Close");

    PanelId Spawn(const std::string& registeredTypeId = "");

   private:
    PanelManager& m_manager;
    std::unique_ptr<SpatialPanel> m_panel;
};

}  // namespace UI
