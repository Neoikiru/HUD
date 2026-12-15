#pragma once

#include <imgui.h>

#include <string>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class TextWidget : public IWidget {
   public:
    TextWidget(std::string text, float fontScale = 1.0f, bool withSeparator = false)
        : m_text(std::move(text)), m_fontScale(fontScale), m_withSeparator(withSeparator) {}

    void Draw() override {
        if (m_fontScale != 1.0f) {
            ImGui::SetWindowFontScale(m_fontScale);
        }
        ImGui::TextWrapped("%s", m_text.c_str());
        if (m_fontScale != 1.0f) {
            ImGui::SetWindowFontScale(1.0f);
        }
        if (m_withSeparator) {
            ImGui::Separator();
        }
    }

    void SetText(std::string text) { m_text = std::move(text); }

   private:
    std::string m_text;
    float m_fontScale = 1.0f;
    bool m_withSeparator = false;
};

}  // namespace UI
