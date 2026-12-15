#pragma once

#include <cstdint>
#include <memory>

namespace Core {
struct SharedState;
class HomeAssistantClient;
}  // namespace Core

namespace UI {

class PanelManager;

using PanelId = uint64_t;
inline constexpr PanelId kInvalidPanelId = 0;

struct PanelContext {
    std::shared_ptr<Core::SharedState> state;
    Core::HomeAssistantClient* haClient = nullptr;
    PanelManager* panelManager = nullptr;
};

}  // namespace UI
