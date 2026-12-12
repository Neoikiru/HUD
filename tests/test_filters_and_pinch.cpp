#include <gtest/gtest.h>

#include "Utils/OneEuroFilter.hpp"
#include "Utils/PinchDetector.hpp"

namespace {

TEST(OneEuroFilterTest, ConvergesToConstantSignal) {
    OneEuroFilter filter(30.0, 1.0, 0.05, 1.0);
    double out = 0.0;
    for (int i = 0; i < 60; ++i) {
        out = filter.filter(42.0, i * (1.0 / 30.0));
    }
    EXPECT_NEAR(out, 42.0, 1e-3);
}

TEST(OneEuroFilterTest, DampensHighFrequencyJitter) {
    OneEuroFilter filter(30.0, 0.8, 0.01, 1.0);
    double maxDeviation = 0.0;
    for (int i = 0; i < 100; ++i) {
        double noisy = 100.0 + ((i % 2 == 0) ? 10.0 : -10.0);
        double smoothed = filter.filter(noisy, i * (1.0 / 30.0));
        if (i > 20) {
            maxDeviation = std::max(maxDeviation, std::abs(smoothed - 100.0));
        }
    }
    EXPECT_LT(maxDeviation, 5.0);
}

TEST(PinchDetectorTest, ScaleInvariantAndHysteresis) {
    Utils::PinchDetector detector(0.35f, 0.45f);

    // Hand scale = 100px (wrist at (0,0), middle MCP at (0,100))
    glm::vec2 wrist(0.0f, 0.0f);
    glm::vec2 mcp(0.0f, 100.0f);

    // Ratio 0.50 -> not pinching
    EXPECT_FALSE(detector.Update(wrist, mcp, glm::vec2(0.0f, 50.0f), glm::vec2(50.0f, 50.0f)));

    // Ratio 0.40 (inside hysteresis band while open) -> still not pinching
    EXPECT_FALSE(detector.Update(wrist, mcp, glm::vec2(0.0f, 50.0f), glm::vec2(40.0f, 50.0f)));

    // Ratio 0.30 (< 0.35 engage) -> pinching!
    EXPECT_TRUE(detector.Update(wrist, mcp, glm::vec2(0.0f, 50.0f), glm::vec2(30.0f, 50.0f)));

    // Ratio 0.40 (inside hysteresis band while pinching) -> stays pinching
    EXPECT_TRUE(detector.Update(wrist, mcp, glm::vec2(0.0f, 50.0f), glm::vec2(40.0f, 50.0f)));

    // Ratio 0.50 (> 0.45 release) -> releases
    EXPECT_FALSE(detector.Update(wrist, mcp, glm::vec2(0.0f, 50.0f), glm::vec2(50.0f, 50.0f)));

    // Scale invariance: 2x closer hand (200px scale), 60px gap -> ratio 0.30 -> pinching!
    EXPECT_TRUE(detector.Update(glm::vec2(0.0f, 0.0f), glm::vec2(0.0f, 200.0f), glm::vec2(0.0f, 100.0f),
                                glm::vec2(60.0f, 100.0f)));
}

}  // namespace
