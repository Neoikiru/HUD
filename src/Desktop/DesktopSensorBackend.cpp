#include "Desktop/DesktopSensorBackend.hpp"

#include <SDL3/SDL_log.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace Desktop {

namespace {

constexpr float kLookSensitivity = 0.005f;
constexpr float kMaxPitchRad = glm::radians(85.0f);
constexpr float kMoveSpeedMetersPerSec = 1.5f;
constexpr float kPointerDepthMeters = 0.35f;

}  // namespace

DesktopSensorBackend::DesktopSensorBackend(std::shared_ptr<Core::SharedState> state, int windowWidth, int windowHeight,
                                           Core::DisplayCalibration dispCalib, int renderWidth, int renderHeight)
    : m_state(std::move(state)),
      m_windowWidth(std::max(windowWidth, 1)),
      m_windowHeight(std::max(windowHeight, 1)),
      m_dispCalib(dispCalib),
      m_renderWidth(std::max(renderWidth, 1)),
      m_renderHeight(std::max(renderHeight, 1)),
      m_mouseX(static_cast<float>(m_windowWidth) * 0.5f),
      m_mouseY(static_cast<float>(m_windowHeight) * 0.5f) {}

void DesktopSensorBackend::Start() {
    SDL_Log("[DesktopSensorBackend] Simulator active: RMB-drag=look, WASD/QE=move, Mouse=pointer, LMB=pinch, R=tare.");
}

void DesktopSensorBackend::Stop() {}

void DesktopSensorBackend::ProcessEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event.button.button == SDL_BUTTON_RIGHT) {
                m_isLooking = true;
            } else if (event.button.button == SDL_BUTTON_LEFT) {
                m_isPinching = true;
                m_hasMouse = true;
                m_mouseX = event.button.x;
                m_mouseY = event.button.y;
            }
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button == SDL_BUTTON_RIGHT) {
                m_isLooking = false;
            } else if (event.button.button == SDL_BUTTON_LEFT) {
                m_isPinching = false;
            }
            break;

        case SDL_EVENT_MOUSE_MOTION:
            m_hasMouse = true;
            m_mouseX = event.motion.x;
            m_mouseY = event.motion.y;
            if (m_isLooking) {
                m_yawRad -= event.motion.xrel * kLookSensitivity;
                m_pitchRad = std::clamp(m_pitchRad - event.motion.yrel * kLookSensitivity, -kMaxPitchRad, kMaxPitchRad);
            }
            break;

        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            bool down = (event.type == SDL_EVENT_KEY_DOWN);
            switch (event.key.key) {
                case SDLK_W:
                    m_keyW = down;
                    break;
                case SDLK_S:
                    m_keyS = down;
                    break;
                case SDLK_A:
                    m_keyA = down;
                    break;
                case SDLK_D:
                    m_keyD = down;
                    break;
                case SDLK_Q:
                    m_keyQ = down;
                    break;
                case SDLK_E:
                    m_keyE = down;
                    break;
                default:
                    break;
            }
            break;
        }

        default:
            break;
    }
}

void DesktopSensorBackend::Update(float deltaTime) {
    if (!m_state) return;

    // 1. Update simulated head orientation
    glm::quat yawQuat = glm::angleAxis(m_yawRad, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::quat pitchQuat = glm::angleAxis(m_pitchRad, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::quat orientation = glm::normalize(yawQuat * pitchQuat);

    {
        std::lock_guard lock(m_state->imuMutex);
        m_state->orientation = orientation;
        m_state->imuAccuracy = 3;
    }

    // 2. Update simulated 6DOF SLAM position
    glm::vec3 forward = orientation * glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 right = orientation * glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 up(0.0f, 1.0f, 0.0f);

    glm::vec3 moveDir(0.0f);
    if (m_keyW) moveDir += forward;
    if (m_keyS) moveDir -= forward;
    if (m_keyD) moveDir += right;
    if (m_keyA) moveDir -= right;
    if (m_keyE) moveDir += up;
    if (m_keyQ) moveDir -= up;

    if (glm::dot(moveDir, moveDir) > 1e-6f) {
        m_position += glm::normalize(moveDir) * (kMoveSpeedMetersPerSec * deltaTime);
    }

    {
        std::lock_guard lock(m_state->slamMtx);
        m_state->slamPosition = m_position;
    }

    // 3. Update simulated 3D hand pointer & 21-joint skeleton
    glm::quat headRot;
    {
        std::lock_guard lock(m_state->imuMutex);
        headRot = m_state->headRotation;
    }

    // Unproject mouse cursor through the exact ARCamera display intrinsics
    float px = (m_mouseX / static_cast<float>(m_windowWidth)) * static_cast<float>(m_renderWidth);
    float py = (m_mouseY / static_cast<float>(m_windowHeight)) * static_cast<float>(m_renderHeight);
    float rayX = (px - m_dispCalib.cx) / m_dispCalib.fx;
    float rayY = (m_dispCalib.cy - py) / m_dispCalib.fy;

    glm::vec3 localIndex(rayX * kPointerDepthMeters, rayY * kPointerDepthMeters, -kPointerDepthMeters);
    glm::vec3 localThumb = m_isPinching ? localIndex : (localIndex + glm::vec3(-0.012f, -0.012f, 0.005f));
    glm::vec3 localWrist = localIndex + glm::vec3(0.0f, -0.045f, 0.02f);

    std::array<glm::vec3, Core::kHandLandmarkCount> worldSkeleton{};
    for (size_t i = 0; i < Core::kHandLandmarkCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(Core::kHandLandmarkCount - 1);
        glm::vec3 localJoint = glm::mix(localWrist, localIndex, t);
        worldSkeleton[i] = m_position + (headRot * localJoint);
    }
    worldSkeleton[0] = m_position + (headRot * localWrist);
    worldSkeleton[4] = m_position + (headRot * localThumb);
    worldSkeleton[8] = m_position + (headRot * localIndex);

    {
        std::lock_guard lock(m_state->handMutex);
        m_state->worldSkeleton = worldSkeleton;
        m_state->hasSkeleton = m_hasMouse;
        m_state->worldWrist = worldSkeleton[0];
        m_state->worldThumb = worldSkeleton[4];
        m_state->worldPointer = worldSkeleton[8];
        m_state->isPointerActive = m_hasMouse;
    }
    m_state->isPinching.store(m_isPinching);
}

}  // namespace Desktop
