#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

#include "Core/AppConfig.hpp"

namespace {

class AppConfigTest : public ::testing::Test {
   protected:
    void SetUp() override {
        unsetenv("HUD_HA_URL");
        unsetenv("HUD_HA_TOKEN");
        unsetenv("HUD_HA_DRY_RUN");
    }

    void TearDown() override {
        unsetenv("HUD_HA_URL");
        unsetenv("HUD_HA_TOKEN");
        unsetenv("HUD_HA_DRY_RUN");
        if (!m_tempFile.empty()) {
            std::filesystem::remove(m_tempFile);
        }
    }

    std::string WriteTempConfig(const std::string& contents) {
        m_tempFile = (std::filesystem::temp_directory_path() / "hud_test_app_config.conf").string();
        std::ofstream out(m_tempFile);
        out << contents;
        return m_tempFile;
    }

    std::string m_tempFile;
};

TEST_F(AppConfigTest, LoadsDefaultsWhenFileMissing) {
    Core::AppConfig cfg = Core::AppConfig::Load("/nonexistent/path/hud.conf");
    EXPECT_EQ(cfg.windowWidth, 240);
    EXPECT_EQ(cfg.windowHeight, 240);
    EXPECT_TRUE(cfg.fullscreen);
    EXPECT_TRUE(cfg.homeAssistant.dryRun);
    EXPECT_TRUE(cfg.homeAssistant.baseUrl.empty());
    EXPECT_TRUE(cfg.homeAssistant.token.empty());
}

TEST_F(AppConfigTest, ParsesConfigFileWithCommentsAndWhitespace) {
    std::string path = WriteTempConfig(R"(
        # Sample HUD config
        window_width = 720
        window_height = 480
        fullscreen = false
        ha_url = http://127.0.0.1:8123
        ha_token = test-token-123
        trim_yaw_deg = 5.5
        display_rotation_deg = 0.0
    )");

    Core::AppConfig cfg = Core::AppConfig::Load(path);
    EXPECT_EQ(cfg.windowWidth, 720);
    EXPECT_EQ(cfg.windowHeight, 480);
    EXPECT_FALSE(cfg.fullscreen);
    EXPECT_EQ(cfg.homeAssistant.baseUrl, "http://127.0.0.1:8123");
    EXPECT_EQ(cfg.homeAssistant.token, "test-token-123");
    EXPECT_FALSE(cfg.homeAssistant.dryRun);
    EXPECT_FLOAT_EQ(cfg.ergonomicTrim.yawDeg, 5.5f);
    EXPECT_FLOAT_EQ(cfg.displayCalib.displayRotationDeg, 0.0f);
}

TEST_F(AppConfigTest, EnvVarsOverrideConfigFile) {
    std::string path = WriteTempConfig("ha_url = http://file.local\nha_token = file-token\n");

    setenv("HUD_HA_URL", "http://env.local:8123", 1);
    setenv("HUD_HA_TOKEN", "env-token", 1);
    setenv("HUD_HA_DRY_RUN", "true", 1);

    Core::AppConfig cfg = Core::AppConfig::Load(path);
    EXPECT_EQ(cfg.homeAssistant.baseUrl, "http://env.local:8123");
    EXPECT_EQ(cfg.homeAssistant.token, "env-token");
    EXPECT_TRUE(cfg.homeAssistant.dryRun);
}

}  // namespace
