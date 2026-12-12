#pragma once

#include <glm/glm.hpp>
#include <string>

namespace Core {

struct DisplayCalibration {
    float fx = 683.0f;
    float fy = 642.0f;
    float cx = 112.0f;
    float cy = 33.0f;
    float nearClip = 0.01f;
    float farClip = 100.0f;
    float displayRotationDeg = -90.0f;
    bool applyBnoMountTransform = true;
};

struct CameraCalibration {
    double fx = 470.32625;
    double fy = 462.44445;
    double cx = 307.40124;
    double cy = 232.84993;
    double k1 = -0.27951;
    double k2 = -0.07980;
    double p1 = 0.01798;
    double p2 = -0.00179;
    glm::vec3 eyeOffset{-0.0554f, -0.0092f, 0.0580f};
};

struct ErgonomicTrim {
    float yawDeg = 0.0f;
    float pitchDeg = 0.0f;
    float rollDeg = 0.0f;
};

struct HomeAssistantConfig {
    std::string baseUrl;
    std::string token;
    bool dryRun = true;
};

struct AppConfig {
    int windowWidth = 240;
    int windowHeight = 240;
    int renderWidth = 0;  // 0 = match window; >0 = render at native HUD resolution and nearest-blit
    int renderHeight = 0;
    bool fullscreen = true;

    DisplayCalibration displayCalib;
    CameraCalibration cameraCalib;
    ErgonomicTrim ergonomicTrim;
    HomeAssistantConfig homeAssistant;

    // Loads defaults, then overrides from optional key=value config file, then environment variables.
    static AppConfig Load(const std::string& configPath = "hud.conf");
};

}  // namespace Core
