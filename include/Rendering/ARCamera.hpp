#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Core/AppConfig.hpp"
#include "Core/SharedState.hpp"

namespace Rendering {

class ARCamera {
   public:
    ARCamera();
    ~ARCamera() = default;

    void Init(const std::shared_ptr<Core::SharedState>& state,
              const Core::DisplayCalibration& dispCalib = Core::DisplayCalibration{},
              const Core::ErgonomicTrim& trim = Core::ErgonomicTrim{}, float screenWidth = 240.0f,
              float screenHeight = 240.0f);

    void Update();

    enum class CalibrationState { NeedsCenter, Calibrated };
    void ResetCalibration() { m_calibState = CalibrationState::NeedsCenter; }

    const glm::mat4& GetProjectionMatrix() const { return m_projectionMatrix; }
    glm::quat GetProcessedRotation() const { return m_processedRotation; }

    const glm::mat4& GetWorldMVP() const { return m_worldMVP; }
    const glm::mat4& GetBodyMVP() const { return m_bodyMVP; }
    const glm::mat4& GetHUDMVP() const { return m_hudMVP; }

   private:
    std::shared_ptr<Core::SharedState> m_state;
    Core::DisplayCalibration m_dispCalib;
    Core::ErgonomicTrim m_trim;
    float m_screenWidth = 240.0f;
    float m_screenHeight = 240.0f;

    glm::mat4 m_projectionMatrix;

    glm::mat4 m_worldMVP;
    glm::mat4 m_bodyMVP;
    glm::mat4 m_hudMVP;

    CalibrationState m_calibState = CalibrationState::NeedsCenter;

    glm::quat m_processedRotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

    // Zeroing state
    glm::quat m_tareRotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
};

}  // namespace Rendering
