#pragma once

#include <imgui.h>

#include <memory>
#include <vector>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class RowWidget : public IWidget {
   public:
    explicit RowWidget(std::vector<std::shared_ptr<IWidget>> children = {}) : m_children(std::move(children)) {}

    void AddChild(std::shared_ptr<IWidget> child) { m_children.push_back(std::move(child)); }

    void Draw() override {
        bool first = true;
        for (auto& child : m_children) {
            if (!child || !child->isVisible) continue;
            if (!first) {
                ImGui::SameLine();
            }
            child->Draw();
            first = false;
        }
    }

   private:
    std::vector<std::shared_ptr<IWidget>> m_children;
};

}  // namespace UI
