#include "Rendering/SpatialUIManager.hpp"

#include <SDL3/SDL_log.h>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl3.h>
#include <imgui.h>

#include "fonts/DejaVuSansMono.hpp"

namespace Rendering {
SpatialUIManager::SpatialUIManager(const int atlasSize) : m_allocator(atlasSize) {}

SpatialUIManager::~SpatialUIManager() { Shutdown(); }

bool SpatialUIManager::Init(SDL_Window* window, SDL_GLContext glContext) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();

    ImFontConfig fontConfig;
    fontConfig.FontDataOwnedByAtlas = false;
    ImFont* mainFont =
        io.Fonts->AddFontFromMemoryTTF((void*)DejaVuSansMono_ttf, DejaVuSansMono_ttf_len, 32.0f, &fontConfig);

    if (mainFont == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[SpatialUIManager] Failed to load baked font from memory!");
    } else {
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "[SpatialUIManager] Baked High-Res Font loaded.");
    }

    ImGui_ImplSDL3_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 300 es");

    SetupAtlasFBO();
    CompilePanelShader();
    SDL_Log("[SpatialUIManager] Initialized. Atlas Size: %dx%d.", GetAtlasSize(), GetAtlasSize());
    return true;
}

void SpatialUIManager::Shutdown() {
    if (m_atlasTexture) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();

        glDeleteFramebuffers(1, &m_FBO);
        glDeleteTextures(1, &m_atlasTexture);
        if (m_panelShaderProgram) {
            glDeleteProgram(m_panelShaderProgram);
            m_panelShaderProgram = 0;
        }
        m_FBO = 0;
        m_atlasTexture = 0;
    }
}

void SpatialUIManager::CompilePanelShader() {
    const char* vertexShaderSource = R"(
        #version 300 es
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;
        uniform mat4 u_MVP;
        out vec2 TexCoord;
        void main() {
            gl_Position = u_MVP * vec4(aPos, 1.0);
            TexCoord = aTexCoord;
        }
    )";

    const char* fragmentShaderSource = R"(
        #version 300 es
        precision mediump float;
        in vec2 TexCoord;
        uniform sampler2D u_Texture;
        out vec4 FragColor;
        void main() {
            FragColor = texture(u_Texture, TexCoord);
        }
    )";

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    m_panelShaderProgram = glCreateProgram();
    glAttachShader(m_panelShaderProgram, vertexShader);
    glAttachShader(m_panelShaderProgram, fragmentShader);
    glLinkProgram(m_panelShaderProgram);

    GLint linked = 0;
    glGetProgramiv(m_panelShaderProgram, GL_LINK_STATUS, &linked);
    if (!linked) {
        char infoLog[512];
        glGetProgramInfoLog(m_panelShaderProgram, sizeof(infoLog), NULL, infoLog);
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[SpatialUIManager] Panel shader link failed: %s", infoLog);
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    m_panelMvpLoc = glGetUniformLocation(m_panelShaderProgram, "u_MVP");

    glUseProgram(m_panelShaderProgram);
    glUniform1i(glGetUniformLocation(m_panelShaderProgram, "u_Texture"), 0);
}

void SpatialUIManager::SetupAtlasFBO() {
    glGenFramebuffers(1, &m_FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);

    glGenTextures(1, &m_atlasTexture);
    glBindTexture(GL_TEXTURE_2D, m_atlasTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, GetAtlasSize(), GetAtlasSize(), 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_atlasTexture, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[SpatialUIManager] Atlas FBO is not complete!");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

AtlasRect SpatialUIManager::AllocateAtlasSlot(int width, int height) {
    auto rect = m_allocator.Allocate(width, height);
    if (!rect.has_value()) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[SpatialUIManager] FATAL: Out of space on the UI Atlas!");
        return AtlasRect{};
    }
    return *rect;
}

void SpatialUIManager::FreeAtlasSlot(uint32_t handle) {
    if (handle != kInvalidAtlasHandle) {
        m_allocator.Free(handle);
    }
}

ImVec2 SpatialUIManager::AllocateAtlasSpace(int width, int height) {
    AtlasRect rect = AllocateAtlasSlot(width, height);
    return ImVec2(static_cast<float>(rect.x), static_cast<float>(rect.y));
}

void SpatialUIManager::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(GetAtlasSize()), static_cast<float>(GetAtlasSize()));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
    ImGui::NewFrame();
}

void SpatialUIManager::EndFrame() {
    ImGui::Render();

    glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    glViewport(0, 0, GetAtlasSize(), GetAtlasSize());

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
}  // namespace Rendering
