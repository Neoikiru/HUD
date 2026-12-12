#include "Drivers/RpiSensorBackend.hpp"

namespace Drivers {

RpiSensorBackend::RpiSensorBackend(std::shared_ptr<Core::SharedState> state, Core::CameraCalibration cameraCalib) {
    m_perception = std::make_unique<Perception::PerceptionService>(state, cameraCalib);
    m_handTracker = std::make_unique<Perception::HandTracker>(state, cameraCalib);
}

RpiSensorBackend::~RpiSensorBackend() { Stop(); }

void RpiSensorBackend::Start() {
    if (m_perception) m_perception->Start();
    if (m_handTracker) m_handTracker->Start();
}

void RpiSensorBackend::Stop() {
    if (m_handTracker) m_handTracker->Stop();
    if (m_perception) m_perception->Stop();
}

}  // namespace Drivers
