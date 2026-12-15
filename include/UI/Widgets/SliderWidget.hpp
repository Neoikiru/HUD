#pragma once

#include <imgui.h>

#include <functional>
#include <string>

#include "UI/Widgets/IWidget.hpp"

namespace UI {

class SliderWidget : public IWidget {
   public:
    SliderWidget(std::string label, float* valuePtr, float minVal, float maxVal,
                 std::function<void(float)> onChanged = nullptr)
        : m_label(std::move(label)),
          m_valuePtr(valuePtr),
          m_minVal(minVal),
          m_maxVal(maxVal),
          m_onChanged(std::move(onChanged)) {}

    void Draw() override {
        float* target = m_valuePtr ? m_valuePtr : &m_ownedValue;
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderFloat(m_label.c_str(), target, m_minVal, m_maxVal)) {
            if (m_onChanged) {
                m_onChanged(*target);
            }
        }
    }

   private:
    std::string m_label;
    float* m_valuePtr = nullptr;
    float m_ownedValue = 0.0f;
    float m_minVal = 0.0f;
    float m_maxVal = 1.0f;
    std::function<void(float)> m_onChanged;
};

}  // namespace UI
