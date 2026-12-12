#pragma once

#include <cstdint>

#include "Core/IActionButton.hpp"

namespace Desktop {

// Keyboard-backed mock for the physical GPIO action button.
// 'R' triggers a double-tap (recenter/tare), 'Space' simulates press/hold/release.
class DesktopButton : public Core::IActionButton {
   public:
    DesktopButton() = default;
    ~DesktopButton() override = default;

    void ProcessEvent(const SDL_Event& event) override;
    void Update() override;

    bool IsPressed() const override { return m_isPressed; }
    bool WasPressed() const override { return m_eventPressed; }
    bool WasReleased() const override { return m_eventReleased; }
    bool IsLongPressed(float seconds) override;
    bool IsDoubleTapped() override { return m_eventDoubleTap; }

   private:
    bool m_isPressed = false;
    bool m_pendingPressed = false;
    bool m_pendingReleased = false;
    bool m_pendingDoubleTap = false;

    bool m_eventPressed = false;
    bool m_eventReleased = false;
    bool m_eventDoubleTap = false;

    uint64_t m_pressStartMs = 0;
    bool m_longPressConsumed = false;
};

}  // namespace Desktop
