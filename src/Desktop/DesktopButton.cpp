#include "Desktop/DesktopButton.hpp"

#include <SDL3/SDL_timer.h>

namespace Desktop {

void DesktopButton::ProcessEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        if (event.key.key == SDLK_R) {
            m_pendingDoubleTap = true;
        } else if (event.key.key == SDLK_SPACE) {
            m_isPressed = true;
            m_pendingPressed = true;
            m_pressStartMs = SDL_GetTicks();
            m_longPressConsumed = false;
        }
    } else if (event.type == SDL_EVENT_KEY_UP) {
        if (event.key.key == SDLK_SPACE) {
            m_isPressed = false;
            m_pendingReleased = true;
        }
    }
}

void DesktopButton::Update() {
    m_eventPressed = m_pendingPressed;
    m_eventReleased = m_pendingReleased;
    m_eventDoubleTap = m_pendingDoubleTap;

    m_pendingPressed = false;
    m_pendingReleased = false;
    m_pendingDoubleTap = false;
}

bool DesktopButton::IsLongPressed(float seconds) {
    if (!m_isPressed || m_longPressConsumed) return false;
    uint64_t elapsed = SDL_GetTicks() - m_pressStartMs;
    if (elapsed >= static_cast<uint64_t>(seconds * 1000.0f)) {
        m_longPressConsumed = true;
        return true;
    }
    return false;
}

}  // namespace Desktop
