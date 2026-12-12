#include <gtest/gtest.h>

#include <glm/gtc/epsilon.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Core/SharedState.hpp"
#include "Rendering/ARCamera.hpp"

namespace {

TEST(ARCameraTest, ProjectionMatrixMatchesCalibration) {
    auto state = std::make_shared<Core::SharedState>();
    Rendering::ARCamera cam;
    Core::DisplayCalibration calib;
    calib.fx = 600.0f;
    calib.fy = 600.0f;
    calib.cx = 120.0f;
    calib.cy = 120.0f;
    calib.nearClip = 0.1f;
    calib.farClip = 100.0f;

    cam.Init(state, calib, Core::ErgonomicTrim{}, 240.0f, 240.0f);
    const glm::mat4& proj = cam.GetProjectionMatrix();

    EXPECT_NEAR(proj[0][0], (2.0f * 600.0f) / 240.0f, 1e-4f);
    EXPECT_NEAR(proj[1][1], (2.0f * 600.0f) / 240.0f, 1e-4f);
    EXPECT_NEAR(proj[2][0], 0.0f, 1e-4f);
    EXPECT_NEAR(proj[2][1], 0.0f, 1e-4f);
    EXPECT_NEAR(proj[2][3], -1.0f, 1e-4f);
}

TEST(ARCameraTest, FirstUpdateTaresToIdentityRotation) {
    auto state = std::make_shared<Core::SharedState>();
    state->orientation = glm::angleAxis(glm::radians(35.0f), glm::vec3(0.0f, 0.0f, 1.0f));

    Rendering::ARCamera cam;
    cam.Init(state);
    cam.Update();

    glm::quat rot = cam.GetProcessedRotation();
    // Identity quaternion (w=±1, xyz=0)
    EXPECT_NEAR(std::abs(rot.w), 1.0f, 1e-4f);
    EXPECT_NEAR(rot.x, 0.0f, 1e-4f);
    EXPECT_NEAR(rot.y, 0.0f, 1e-4f);
    EXPECT_NEAR(rot.z, 0.0f, 1e-4f);
}

TEST(ARCameraTest, SlamTranslationAffectsWorldButNotBodyOrHud) {
    auto state = std::make_shared<Core::SharedState>();
    Rendering::ARCamera cam;
    cam.Init(state);
    cam.Update();

    glm::mat4 initialWorld = cam.GetWorldMVP();
    glm::mat4 initialBody = cam.GetBodyMVP();
    glm::mat4 initialHud = cam.GetHUDMVP();

    {
        std::lock_guard lock(state->slamMtx);
        state->slamPosition = glm::vec3(1.5f, 0.2f, -0.8f);
    }
    cam.Update();

    EXPECT_NE(cam.GetWorldMVP(), initialWorld);
    EXPECT_EQ(cam.GetBodyMVP(), initialBody);
    EXPECT_EQ(cam.GetHUDMVP(), initialHud);
}

}  // namespace
