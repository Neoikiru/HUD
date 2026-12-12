#include <iostream>
#include <memory>

#include "Core/AppConfig.hpp"
#include "Core/Engine.hpp"
#include "Core/SharedState.hpp"
#include "Utils/Logger.hpp"

#ifdef HUD_PLATFORM_RPI5
#include "Drivers/GpioButton.hpp"
#include "Drivers/RpiSensorBackend.hpp"
#else
#include "Desktop/DesktopButton.hpp"
#include "Desktop/DesktopSensorBackend.hpp"
#endif

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    try {
        Core::Logger::Init();

        Core::AppConfig config = Core::AppConfig::Load();
        auto state = std::make_shared<Core::SharedState>();
        Core::Engine app(state);

#ifdef HUD_PLATFORM_RPI5
        auto button = std::make_unique<Drivers::GpioButton>(17);
        auto sensors = std::make_unique<Drivers::RpiSensorBackend>(state, config.cameraCalib);
#else
        // Render at authentic 240x240 Pi HUD resolution and nearest-blit to a 720x720 window
        config.windowWidth = 720;
        config.windowHeight = 720;
        config.renderWidth = 240;
        config.renderHeight = 240;
        config.fullscreen = false;
        config.displayCalib.cx = 120.0f;
        config.displayCalib.cy = 120.0f;
        config.displayCalib.displayRotationDeg = 0.0f;
        config.displayCalib.applyBnoMountTransform = false;

        auto button = std::make_unique<Desktop::DesktopButton>();
        auto sensors = std::make_unique<Desktop::DesktopSensorBackend>(state, config.windowWidth, config.windowHeight,
                                                                       config.displayCalib, config.renderWidth,
                                                                       config.renderHeight);
#endif

        app.Initialize(config, std::move(button), std::move(sensors));
        app.Run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] Application crashed: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}
