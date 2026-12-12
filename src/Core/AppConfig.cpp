#include "Core/AppConfig.hpp"

#include <SDL3/SDL_log.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace Core {

namespace {

std::string Trim(const std::string& s) {
    auto start = std::find_if_not(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); });
    auto end = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) { return std::isspace(c); }).base();
    if (start >= end) return "";
    return std::string(start, end);
}

bool ParseBool(const std::string& value) {
    std::string lower = value;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lower == "1" || lower == "true" || lower == "yes" || lower == "on";
}

void ApplyKeyValue(AppConfig& cfg, const std::string& key, const std::string& value) {
    try {
        if (key == "window_width") {
            cfg.windowWidth = std::stoi(value);
        } else if (key == "window_height") {
            cfg.windowHeight = std::stoi(value);
        } else if (key == "fullscreen") {
            cfg.fullscreen = ParseBool(value);
        } else if (key == "ha_url") {
            cfg.homeAssistant.baseUrl = value;
        } else if (key == "ha_token") {
            cfg.homeAssistant.token = value;
        } else if (key == "ha_dry_run") {
            cfg.homeAssistant.dryRun = ParseBool(value);
        } else if (key == "trim_yaw_deg") {
            cfg.ergonomicTrim.yawDeg = std::stof(value);
        } else if (key == "trim_pitch_deg") {
            cfg.ergonomicTrim.pitchDeg = std::stof(value);
        } else if (key == "trim_roll_deg") {
            cfg.ergonomicTrim.rollDeg = std::stof(value);
        } else if (key == "display_rotation_deg") {
            cfg.displayCalib.displayRotationDeg = std::stof(value);
        }
    } catch (const std::exception& e) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[AppConfig] Failed to parse '%s=%s': %s", key.c_str(), value.c_str(),
                    e.what());
    }
}

}  // namespace

AppConfig AppConfig::Load(const std::string& configPath) {
    AppConfig cfg;

    if (!configPath.empty()) {
        std::ifstream file(configPath);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                std::string trimmed = Trim(line);
                if (trimmed.empty() || trimmed[0] == '#') continue;

                auto sep = trimmed.find('=');
                if (sep == std::string::npos) continue;

                std::string key = Trim(trimmed.substr(0, sep));
                std::string value = Trim(trimmed.substr(sep + 1));
                ApplyKeyValue(cfg, key, value);
            }
            SDL_Log("[AppConfig] Loaded configuration from %s", configPath.c_str());
        }
    }

    // Environment variables take precedence over file values
    if (const char* url = std::getenv("HUD_HA_URL")) {
        cfg.homeAssistant.baseUrl = url;
    }
    if (const char* token = std::getenv("HUD_HA_TOKEN")) {
        cfg.homeAssistant.token = token;
    }
    if (const char* dryRun = std::getenv("HUD_HA_DRY_RUN")) {
        cfg.homeAssistant.dryRun = ParseBool(dryRun);
    } else if (!cfg.homeAssistant.baseUrl.empty() && !cfg.homeAssistant.token.empty()) {
        cfg.homeAssistant.dryRun = false;
    }

    return cfg;
}

}  // namespace Core
