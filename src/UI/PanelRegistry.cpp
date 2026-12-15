#include "UI/PanelRegistry.hpp"

#include <SDL3/SDL_log.h>

#include <algorithm>

namespace UI {

PanelRegistry& PanelRegistry::Instance() {
    static PanelRegistry instance;
    return instance;
}

void PanelRegistry::Register(PanelMeta meta, PanelFactoryFn factory) {
    if (meta.id.empty() || !factory) return;

    // Prevent duplicate registrations with the same ID
    if (Find(meta.id) != nullptr) {
        return;
    }

    m_entries.push_back(PanelEntry{std::move(meta), std::move(factory)});
}

const PanelEntry* PanelRegistry::Find(const std::string& id) const {
    for (const auto& entry : m_entries) {
        if (entry.meta.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

std::map<std::string, std::vector<const PanelEntry*>> PanelRegistry::GetByCategory() const {
    std::map<std::string, std::vector<const PanelEntry*>> grouped;
    for (const auto& entry : m_entries) {
        std::string cat = entry.meta.category.empty() ? "General" : entry.meta.category;
        grouped[cat].push_back(&entry);
    }
    return grouped;
}

PanelId PanelRegistry::SpawnOrToggle(const std::string& id, PanelManager& manager, const PanelContext& ctx) const {
    const PanelEntry* entry = Find(id);
    if (!entry) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[PanelRegistry] Unknown panel id: %s", id.c_str());
        return kInvalidPanelId;
    }

    if (entry->meta.singleton) {
        if (SpatialPanel* existing = manager.FindByTypeId(id)) {
            manager.Destroy(existing->GetPanelId());
            return kInvalidPanelId;
        }
    }

    auto panel = entry->factory(manager.GetUIManager(), ctx);
    if (!panel) return kInvalidPanelId;

    panel->setVisible(true);
    return manager.Spawn(std::move(panel), id);
}

}  // namespace UI
