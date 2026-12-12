#include "Rendering/DisplayManager.hpp"

#include <SDL3/SDL.h>

#include "glad/glad.h"

namespace Rendering {

DisplayManager::DisplayManager() = default;

DisplayManager::~DisplayManager() { Shutdown(); }

bool DisplayManager::Init(const DisplayConfig& config) {
    // Use OpenGL ES 3.0
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

    // Request depth buffer
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    // Prepare SDL flags
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (config.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;

    m_window = SDL_CreateWindow(config.title.c_str(), config.width, config.height, flags);
    if (!m_window) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[Display Manager] Window creation failed: %s", SDL_GetError());
        return false;
    }

    m_glContext = SDL_GL_CreateContext(m_window);
    if (!m_glContext) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[Display Manager] OpenGL Context creation failed: %s", SDL_GetError());
        return false;
    }

    if (!gladLoadGLES2Loader((GLADloadproc)SDL_GL_GetProcAddress)) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[Display Manager] Failed to initialize GLAD/OpenGL pointers!");
        return false;
    }
    SDL_Log("[Display Manager] OpenGL Loaded! Vendor: %s", glGetString(GL_VENDOR));
    SDL_Log("[Display Manager] OpenGL Renderer: %s", glGetString(GL_RENDERER));
    SDL_Log("[Display Manager] OpenGL Version: %s", glGetString(GL_VERSION));

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    SDL_GL_SetSwapInterval(0);

    m_width = config.width;
    m_height = config.height;
    m_renderWidth = config.renderWidth;
    m_renderHeight = config.renderHeight;

    if (m_renderWidth > 0 && m_renderHeight > 0) {
        SetupRenderFBO();
    }

    SDL_Log("[Display Manager] OpenGL Display Initialized: %dx%d (render: %dx%d)", m_width, m_height,
            m_renderWidth > 0 ? m_renderWidth : m_width, m_renderHeight > 0 ? m_renderHeight : m_height);
    return true;
}

void DisplayManager::SetupRenderFBO() {
    glGenFramebuffers(1, &m_renderFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_renderFBO);

    glGenTextures(1, &m_renderColorTex);
    glBindTexture(GL_TEXTURE_2D, m_renderColorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_renderWidth, m_renderHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_renderColorTex, 0);

    glGenRenderbuffers(1, &m_renderDepthRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, m_renderDepthRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, m_renderWidth, m_renderHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_renderDepthRBO);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "[Display Manager] Offscreen render FBO is incomplete!");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DisplayManager::Shutdown() {
    if (m_renderDepthRBO) {
        glDeleteRenderbuffers(1, &m_renderDepthRBO);
        m_renderDepthRBO = 0;
    }
    if (m_renderColorTex) {
        glDeleteTextures(1, &m_renderColorTex);
        m_renderColorTex = 0;
    }
    if (m_renderFBO) {
        glDeleteFramebuffers(1, &m_renderFBO);
        m_renderFBO = 0;
    }
    if (m_glContext) {
        SDL_GL_DestroyContext(m_glContext);
        m_glContext = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
}

void DisplayManager::BeginFrame() {
    if (m_renderFBO) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_renderFBO);
        glViewport(0, 0, m_renderWidth, m_renderHeight);
    } else {
        int fbW = m_width;
        int fbH = m_height;
        if (m_window) {
            SDL_GetWindowSizeInPixels(m_window, &fbW, &fbH);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, fbW, fbH);
    }
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void DisplayManager::EndFrame() {
    if (m_renderFBO && m_window) {
        int fbW = m_width;
        int fbH = m_height;
        SDL_GetWindowSizeInPixels(m_window, &fbW, &fbH);

        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_renderFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(0, 0, m_renderWidth, m_renderHeight, 0, 0, fbW, fbH, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    SDL_GL_SwapWindow(m_window);
}

}  // namespace Rendering