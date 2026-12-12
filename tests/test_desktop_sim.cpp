#include <SDL3/SDL_events.h>
#include <gtest/gtest.h>

#include <memory>

#include "Core/SharedState.hpp"
#include "Desktop/DesktopButton.hpp"
#include "Desktop/DesktopSensorBackend.hpp"

namespace {

TEST(DesktopButtonTest, RKeyTriggersOneFrameDoubleTap) {
    Desktop::DesktopButton btn;

    SDL_Event keyDown{};
    keyDown.type = SDL_EVENT_KEY_DOWN;
    keyDown.key.key = SDLK_R;
    keyDown.key.repeat = false;

    btn.ProcessEvent(keyDown);
    btn.Update();
    EXPECT_TRUE(btn.IsDoubleTapped());

    // Next frame should clear the one-frame event
    btn.Update();
    EXPECT_FALSE(btn.IsDoubleTapped());
}

TEST(DesktopButtonTest, SpaceKeyTracksPressAndRelease) {
    Desktop::DesktopButton btn;

    SDL_Event down{};
    down.type = SDL_EVENT_KEY_DOWN;
    down.key.key = SDLK_SPACE;
    down.key.repeat = false;
    btn.ProcessEvent(down);
    btn.Update();
    EXPECT_TRUE(btn.IsPressed());
    EXPECT_TRUE(btn.WasPressed());
    EXPECT_FALSE(btn.WasReleased());

    SDL_Event up{};
    up.type = SDL_EVENT_KEY_UP;
    up.key.key = SDLK_SPACE;
    btn.ProcessEvent(up);
    btn.Update();
    EXPECT_FALSE(btn.IsPressed());
    EXPECT_FALSE(btn.WasPressed());
    EXPECT_TRUE(btn.WasReleased());
}

TEST(DesktopSensorBackendTest, MouseLookAndWasdUpdateSharedState) {
    auto state = std::make_shared<Core::SharedState>();
    Desktop::DesktopSensorBackend backend(state, 720, 720);

    // Right-click down + mouse drag
    SDL_Event rmbDown{};
    rmbDown.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    rmbDown.button.button = SDL_BUTTON_RIGHT;
    backend.ProcessEvent(rmbDown);

    SDL_Event motion{};
    motion.type = SDL_EVENT_MOUSE_MOTION;
    motion.motion.x = 360.0f;
    motion.motion.y = 360.0f;
    motion.motion.xrel = 100.0f;
    motion.motion.yrel = -50.0f;
    backend.ProcessEvent(motion);

    // Press W to move forward
    SDL_Event keyW{};
    keyW.type = SDL_EVENT_KEY_DOWN;
    keyW.key.key = SDLK_W;
    backend.ProcessEvent(keyW);

    // Left-click to pinch
    SDL_Event lmbDown{};
    lmbDown.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    lmbDown.button.button = SDL_BUTTON_LEFT;
    lmbDown.button.x = 360.0f;
    lmbDown.button.y = 360.0f;
    backend.ProcessEvent(lmbDown);

    backend.Update(1.0f);

    EXPECT_NE(backend.GetYawRadians(), 0.0f);
    EXPECT_NE(backend.GetPitchRadians(), 0.0f);
    EXPECT_GT(glm::length(state->slamPosition), 1.0f);
    EXPECT_TRUE(state->isPointerActive);
    EXPECT_TRUE(state->hasSkeleton);
    EXPECT_TRUE(state->isPinching.load());
}

}  // namespace
