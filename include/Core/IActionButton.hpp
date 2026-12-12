#pragma once

#include <SDL3/SDL_events.h>

namespace Core {

class IActionButton {
   public:
    virtual ~IActionButton() = default;

    virtual void ProcessEvent(const SDL_Event& event) { (void)event; }
    virtual void Update() = 0;

    virtual bool IsPressed() const = 0;
    virtual bool WasPressed() const = 0;
    virtual bool WasReleased() const = 0;

    virtual bool IsLongPressed(float seconds) = 0;
    virtual bool IsDoubleTapped() = 0;
};

}  // namespace Core
