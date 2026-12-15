#pragma once

#include <imgui.h>

#include <functional>
#include <string>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class ToggleWidget : public IWidget {
   public:
    ToggleWidget(std::string label, bool* valuePtr, std::function<void(bool)> onChanged = nullptr,
                 ImVec2 size = ImVec2(-1.0f, 64.0f))
        : m_label(std::move(label)), m_valuePtr(valuePtr), m_onChanged(std::move(onChanged)), m_size(size) {}

    void Draw() override {
        bool state = m_valuePtr ? *m_valuePtr : m_ownedValue;
        const bool pushedColor = state;
        std::string display = m_label + ": " + (state ? "ON" : "OFF");

        if (pushedColor) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.65f, 0.45f, 0.9f));
        }

        if (ImGui::Button(display.c_str(), m_size)) {
            state = !state;
            if (m_valuePtr) {
                *m_valuePtr = state;
            } else {
                m_ownedValue = state;
            }
            if (m_onChanged) {
                m_onChanged(state);
            }
        }

        if (pushedColor) {
            ImGui::PopStyleColor();
        }
    }

   private:
    std::string m_label;
    bool* m_valuePtr = nullptr;
    bool m_ownedValue = false;
    std::function<void(bool)> m_onChanged;
    ImVec2 m_size;
};

}  // namespace UI
