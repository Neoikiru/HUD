#pragma once

#include <memory>

#include "Core/AppConfig.hpp"
#include "Core/ISensorBackend.hpp"
#include "Core/SharedState.hpp"
#include "Perception/HandTracking/HandTracking.hpp"
#include "Perception/PerceptionService.hpp"

namespace Drivers {

class RpiSensorBackend : public Core::ISensorBackend {
   public:
    RpiSensorBackend(std::shared_ptr<Core::SharedState> state, Core::CameraCalibration cameraCalib);
    ~RpiSensorBackend() override;

    void Start() override;
    void Stop() override;

   private:
    std::unique_ptr<Perception::PerceptionService> m_perception;
    std::unique_ptr<Perception::HandTracker> m_handTracker;
};

}  // namespace Drivers
