#pragma once

#include <imgui.h>

#include <functional>
#include <string>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class ButtonWidget : public IWidget {
   public:
    ButtonWidget(std::string label, std::function<void()> onClick, std::string title = "",
                 ImVec2 size = ImVec2(-1.0f, 64.0f))
        : m_label(std::move(label)), m_onClick(std::move(onClick)), m_title(std::move(title)), m_size(size) {}

    void Draw() override {
        if (!m_title.empty()) {
            ImGui::SetWindowFontScale(1.4f);
            ImGui::Text("%s", m_title.c_str());
            ImGui::SetWindowFontScale(1.0f);
            ImGui::Separator();
        }

        if (ImGui::Button(m_label.c_str(), m_size)) {
            if (m_onClick) {
                m_onClick();
            }
        }
    }

   private:
    std::string m_label;
    std::function<void()> m_onClick;
    std::string m_title;
    ImVec2 m_size;
};

}  // namespace UI
