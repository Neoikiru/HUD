#pragma once
#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <imgui.h>

#include <glm/glm.hpp>

#include "Rendering/AtlasAllocator.hpp"

namespace Rendering {
struct AtlasSlot {
    int id;
    glm::vec2 uvTopLeft;
    glm::vec2 uvBottomRight;
};

class SpatialUIManager {
   public:
    SpatialUIManager(int atlasSize = 2048);

    ~SpatialUIManager();

    bool Init(SDL_Window* window, SDL_GLContext glContext);

    void Shutdown();

    void BeginFrame();

    void EndFrame();

    AtlasRect AllocateAtlasSlot(int width, int height);
    void FreeAtlasSlot(uint32_t handle);
    ImVec2 AllocateAtlasSpace(int width, int height);

    unsigned int GetAtlasTextureID() const { return m_atlasTexture; }
    int GetAtlasSize() const { return m_allocator.GetAtlasSize(); }
    unsigned int GetPanelShaderProgram() const { return m_panelShaderProgram; }
    int GetPanelMvpLocation() const { return m_panelMvpLoc; }

   private:
    unsigned int m_FBO = 0;
    unsigned int m_atlasTexture = 0;
    unsigned int m_panelShaderProgram = 0;
    int m_panelMvpLoc = -1;
    AtlasAllocator m_allocator;

    void SetupAtlasFBO();
    void CompilePanelShader();
};
}  // namespace Rendering
