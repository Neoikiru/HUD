#pragma once

#include <imgui.h>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class SeparatorWidget : public IWidget {
   public:
    void Draw() override { ImGui::Separator(); }
};

}  // namespace UI
