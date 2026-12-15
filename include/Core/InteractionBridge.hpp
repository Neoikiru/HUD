#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "Core/SharedState.hpp"
#include "UI/SpatialPanel.hpp"

namespace Core {
class InteractionBridge {
   public:
    // Check if pointer is hovering over UI panel
    bool Update(std::shared_ptr<SharedState> state, const std::vector<std::unique_ptr<UI::SpatialObject>>& objects);
    bool Update(std::shared_ptr<SharedState> state, const std::vector<std::unique_ptr<UI::SpatialPanel>>& panels);

   private:
    bool m_lastButtonDown = false;
};
}  // namespace Core
