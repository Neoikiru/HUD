#pragma once
#include <SDL3/SDL.h>

#include <string>

namespace Rendering {

struct DisplayConfig {
    std::string title = "HUD";
    int width = 240;
    int height = 240;
    int renderWidth = 0;  // 0 = match window framebuffer size; >0 = render at this resolution and nearest-blit
    int renderHeight = 0;
    bool fullscreen = false;
};

class DisplayManager {
   public:
    DisplayManager();
    ~DisplayManager();

    bool Init(const DisplayConfig& config);
    void Shutdown();
    void BeginFrame();
    void EndFrame();

    SDL_Window* GetWindow() const { return m_window; }
    SDL_GLContext GetContext() const { return m_glContext; }

   private:
    void SetupRenderFBO();

    SDL_Window* m_window = nullptr;
    SDL_GLContext m_glContext = nullptr;
    int m_width = 240;
    int m_height = 240;
    int m_renderWidth = 0;
    int m_renderHeight = 0;

    unsigned int m_renderFBO = 0;
    unsigned int m_renderColorTex = 0;
    unsigned int m_renderDepthRBO = 0;
};

}  // namespace Rendering
