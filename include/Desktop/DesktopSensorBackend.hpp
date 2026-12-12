#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>

#include "Core/AppConfig.hpp"
#include "Core/ISensorBackend.hpp"
#include "Core/SharedState.hpp"

namespace Desktop {

// Pure mouse/keyboard simulator for IMU head tracking, 6DOF SLAM movement, and 3D hand pointer/pinch.
// Controls:
//   - Right-click + drag : rotate head (yaw/pitch)
//   - W/A/S/D + Q/E      : move 6DOF position in world space
//   - Mouse cursor       : aim 3D hand pointer & synthetic 21-joint skeleton
//   - Left-click         : pinch
class DesktopSensorBackend : public Core::ISensorBackend {
   public:
    DesktopSensorBackend(std::shared_ptr<Core::SharedState> state, int windowWidth, int windowHeight,
                         Core::DisplayCalibration dispCalib = Core::DisplayCalibration{}, int renderWidth = 240,
                         int renderHeight = 240);
    ~DesktopSensorBackend() override = default;

    void Start() override;
    void Stop() override;
    void ProcessEvent(const SDL_Event& event) override;
    void Update(float deltaTime) override;

    float GetYawRadians() const { return m_yawRad; }
    float GetPitchRadians() const { return m_pitchRad; }
    glm::vec3 GetPosition() const { return m_position; }

   private:
    std::shared_ptr<Core::SharedState> m_state;
    int m_windowWidth = 720;
    int m_windowHeight = 720;
    Core::DisplayCalibration m_dispCalib;
    int m_renderWidth = 240;
    int m_renderHeight = 240;

    // Simulated head orientation (right-handed OpenGL: yaw around +Y, pitch around +X)
    float m_yawRad = 0.0f;
    float m_pitchRad = 0.0f;
    bool m_isLooking = false;

    // Simulated 6DOF position
    glm::vec3 m_position{0.0f, 0.0f, 0.0f};
    bool m_keyW = false;
    bool m_keyS = false;
    bool m_keyA = false;
    bool m_keyD = false;
    bool m_keyQ = false;
    bool m_keyE = false;

    // Simulated hand pointer & pinch
    float m_mouseX = 360.0f;
    float m_mouseY = 360.0f;
    bool m_hasMouse = false;
    bool m_isPinching = false;
};

}  // namespace Desktop
