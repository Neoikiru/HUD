#pragma once

#include <imgui.h>

#include <memory>
#include <string>
#include <vector>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

// Collapsible section widget with a large pinch-friendly header toggle.
class CollapsibleWidget : public IWidget {
   public:
    CollapsibleWidget(std::string title, bool expandedByDefault = false,
                      std::vector<std::shared_ptr<IWidget>> children = {})
        : m_title(std::move(title)), m_expanded(expandedByDefault), m_children(std::move(children)) {}

    void AddChild(std::shared_ptr<IWidget> child) { m_children.push_back(std::move(child)); }

    void SetExpanded(bool expanded) { m_expanded = expanded; }
    bool IsExpanded() const { return m_expanded; }

    void Draw() override {
        std::string header = (m_expanded ? "[-] " : "[+] ") + m_title;
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.22f, 0.32f, 0.90f));
        if (ImGui::Button(header.c_str(), ImVec2(-1.0f, 56.0f))) {
            m_expanded = !m_expanded;
        }
        ImGui::PopStyleColor();

        if (m_expanded) {
            ImGui::Indent(12.0f);
            for (auto& child : m_children) {
                if (child && child->isVisible) {
                    child->Draw();
                }
            }
            ImGui::Unindent(12.0f);
        }
    }

   private:
    std::string m_title;
    bool m_expanded = false;
    std::vector<std::shared_ptr<IWidget>> m_children;
};

}  // namespace UI
