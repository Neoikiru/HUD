#pragma once

#include <SDL3/SDL_events.h>

namespace Core {

class ISensorBackend {
   public:
    virtual ~ISensorBackend() = default;

    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual void ProcessEvent(const SDL_Event& event) { (void)event; }
    virtual void Update(float deltaTime) { (void)deltaTime; }
};

}  // namespace Core
