#include <iostream>
#include <memory>

#include "Core/AppConfig.hpp"
#include "Core/Engine.hpp"
#include "Core/SharedState.hpp"
#include "Utils/Logger.hpp"

#ifdef HUD_PLATFORM_RPI5
#include "Drivers/GpioButton.hpp"
#include "Drivers/RpiSensorBackend.hpp"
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
        std::unique_ptr<Core::IActionButton> button = nullptr;
        std::unique_ptr<Core::ISensorBackend> sensors = nullptr;
#endif

        app.Initialize(config, std::move(button), std::move(sensors));
        app.Run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] Application crashed: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}
