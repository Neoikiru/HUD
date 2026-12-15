#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Rendering/SpatialUIManager.hpp"
#include "UI/PanelContext.hpp"
#include "UI/PanelManager.hpp"
#include "UI/SpatialPanel.hpp"

namespace UI {

struct PanelMeta {
    std::string id;
    std::string title;
    std::string category;
    bool singleton = true;
};

using PanelFactoryFn =
    std::function<std::unique_ptr<SpatialPanel>(std::shared_ptr<Rendering::SpatialUIManager>, const PanelContext&)>;

struct PanelEntry {
    PanelMeta meta;
    PanelFactoryFn factory;
};

class PanelRegistry {
   public:
    static PanelRegistry& Instance();

    void Register(PanelMeta meta, PanelFactoryFn factory);

    const std::vector<PanelEntry>& GetAll() const { return m_entries; }
    const PanelEntry* Find(const std::string& id) const;
    std::map<std::string, std::vector<const PanelEntry*>> GetByCategory() const;

    // Spawns a panel by registered ID. If meta.singleton is true and one is already open, closes it (toggle).
    PanelId SpawnOrToggle(const std::string& id, PanelManager& manager, const PanelContext& ctx) const;

   private:
    PanelRegistry() = default;
    std::vector<PanelEntry> m_entries;
};

}  // namespace UI

#define REGISTER_HUD_PANEL(PanelClass)                                                     \
    namespace {                                                                            \
    struct PanelClass##Registrar {                                                         \
        PanelClass##Registrar() {                                                          \
            ::UI::PanelRegistry::Instance().Register(                                      \
                PanelClass::Meta(),                                                        \
                [](std::shared_ptr<::Rendering::SpatialUIManager> uiMgr,                   \
                   const ::UI::PanelContext& ctx) -> std::unique_ptr<::UI::SpatialPanel> { \
                    return std::make_unique<PanelClass>(std::move(uiMgr), ctx);            \
                });                                                                        \
        }                                                                                  \
    };                                                                                     \
    static const PanelClass##Registrar g_##PanelClass##RegistrarInstance{};                \
    }  // namespace
