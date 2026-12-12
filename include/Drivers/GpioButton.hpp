#pragma once
#include <cstdint>
#include <memory>

#include "Core/IActionButton.hpp"

namespace Drivers {

class GpioButton : public Core::IActionButton {
   public:
    explicit GpioButton(int pin);
    ~GpioButton() override;

    void Update() override;

    bool IsPressed() const override;
    bool WasPressed() const override;
    bool WasReleased() const override;

    bool IsLongPressed(float seconds) override;
    bool IsDoubleTapped() override;

    int GetClickCount() const;

   private:
    struct Impl;
    std::unique_ptr<Impl> m_pImpl;
    int m_pin;

    bool m_isPressed = false;
    bool m_wasPressed = false;

    bool m_eventPressed = false;
    bool m_eventReleased = false;
    bool m_eventDoubleTap = false;

    uint64_t m_pressStartTime = 0;
    uint64_t m_lastClickTime = 0;
    bool m_longPressConsumed = false;

    int m_clickCount = 0;
};

}  // namespace Drivers