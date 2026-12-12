#pragma once
#include <imgui.h>

#include <functional>
#include <string>

#include "IWidget.hpp"

namespace UI {
class ButtonWidget : public IWidget {
   public:
    // Label, click callback, and optional section title
    ButtonWidget(const std::string& label, std::function<void()> onClick, const std::string& title = "")
        : m_label(label), m_onClick(onClick), m_title(title) {}

    void Draw() override {
        if (!m_title.empty()) {
            ImGui::SetWindowFontScale(1.5f);
            ImGui::Text("%s", m_title.c_str());
            ImGui::SetWindowFontScale(1.0f);
            ImGui::Separator();
        }

        // Fill width with large hit target
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - 200) * 0.5f);
        if (ImGui::Button(m_label.c_str(), ImVec2(200, 120))) {
            m_onClick();
        }
    }

   private:
    std::string m_label;
    std::function<void()> m_onClick;
    std::string m_title;
};
}  // namespace UI
