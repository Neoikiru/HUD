#include "Perception/HandTracking/HandTracking.hpp"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>

#include "Core/ThreadUtils.hpp"

namespace Perception {

namespace {

glm::vec3 MapCameraPixelToLocal3D(const cv::Point2f& pixel, float depthZ, const Core::CameraCalibration& calib) {
    float ray_x = (pixel.x - static_cast<float>(calib.cx)) / static_cast<float>(calib.fx);
    float ray_y = (pixel.y - static_cast<float>(calib.cy)) / static_cast<float>(calib.fy);

    glm::vec3 cam3D(ray_x * depthZ, ray_y * depthZ, depthZ);
    glm::vec3 local3D = cam3D - calib.eyeOffset;

    return glm::vec3(local3D.x, -local3D.y, -local3D.z);
}

}  // namespace

HandTracker::HandTracker(const std::shared_ptr<Core::SharedState>& state, Core::CameraCalibration cameraCalib)
    : m_state(state), m_cameraCalib(cameraCalib) {}

HandTracker::~HandTracker() { Stop(); }

bool HandTracker::Init() {
    const float mean_vals[3] = {0.f, 0.f, 0.f};
    const float norm_vals[3] = {1 / 255.f, 1 / 255.f, 1 / 255.f};

    m_handTracker = std::make_unique<Hand>();

    int ret = m_handTracker->load(192, mean_vals, norm_vals, false, 1);
    if (ret != 0) {
        return false;
    }

    InitFilters();

    return true;
}

void HandTracker::Start() {
    if (m_running.exchange(true)) return;
    m_thread = std::thread(&HandTracker::WorkerLoop, this);
}

void HandTracker::Stop() {
    if (!m_running.exchange(false)) return;

    if (m_thread.joinable()) {
        m_thread.join();
    }
}

void HandTracker::WorkerLoop() {
    Core::ThreadUtils::SetThreadName("HandTracker");
    cv::setNumThreads(1);

    SDL_Log("[HandTracking] Hand Tracker Thread Started on Core 2");

    if (Init()) {
        SDL_Log("[HandTracking] Initialized Hand Tracker");
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[HandTracking] Failed to load models for NCNN!");
        return;
    }

    Core::ThreadUtils::PinThreadToCore(2);

    while (m_running.load()) {
        std::shared_ptr<Core::CameraFrame> frame = nullptr;
        {
            std::lock_guard<std::mutex> lock(m_state->cameraMutex);
            if (!m_state->cameraQueue.empty()) {
                const auto& latest = m_state->cameraQueue.back();
                if (latest && latest->timestamp_us != m_lastFrameTimestampUs) {
                    frame = latest;
                    m_lastFrameTimestampUs = latest->timestamp_us;
                }
            }
        }

        // Process new frame only
        if (frame) {
            uint64_t startTime = SDL_GetTicks();

            std::vector<PalmObject> data;

            // Wrap frame in OpenCV matrix
            cv::Mat cv_frame(frame->height, frame->width, CV_8UC3, frame->data->data(), frame->stride);
            m_handTracker->detect(cv_frame, data);

            glm::vec3 calculatedWorldPointer(0.0f);
            glm::vec3 calculatedWorldWrist(0.0f);
            glm::vec3 calculatedWorldThumb(0.0f);
            std::array<glm::vec3, Core::kHandLandmarkCount> calculatedWorldSkeleton{};
            bool validWorldPointer = false;
            bool currentlyPinching = false;

            if (!data.empty() && data[0].skeleton.size() >= Core::kHandLandmarkCount) {
                double timestamp_sec = SDL_GetTicksNS() / 1000000000.0;

                // Filter first detected hand
                PalmObject& hand = data[0];
                for (size_t i = 0; i < Core::kHandLandmarkCount; i++) {
                    hand.skeleton[i].x = filters_x[i]->filter(hand.skeleton[i].x, timestamp_sec);
                    hand.skeleton[i].y = filters_y[i]->filter(hand.skeleton[i].y, timestamp_sec);
                }

                // Calculate local 3D positions at 20cm base depth
                constexpr float safeDepthMeters = 0.20f;
                std::array<glm::vec3, Core::kHandLandmarkCount> localSkeleton{};
                for (size_t i = 0; i < Core::kHandLandmarkCount; i++) {
                    localSkeleton[i] = MapCameraPixelToLocal3D(hand.skeleton[i], safeDepthMeters, m_cameraCalib);
                }

                glm::vec3& wrist = localSkeleton[0];
                glm::vec3& thumbTip = localSkeleton[4];
                glm::vec3& indexTip = localSkeleton[8];

                // Scale-invariant pinch detection with hysteresis
                glm::vec2 wristPix(hand.skeleton[0].x, hand.skeleton[0].y);
                glm::vec2 middleMcpPix(hand.skeleton[9].x, hand.skeleton[9].y);
                glm::vec2 thumbPix(hand.skeleton[4].x, hand.skeleton[4].y);
                glm::vec2 indexPix(hand.skeleton[8].x, hand.skeleton[8].y);

                currentlyPinching = m_pinchDetector.Update(wristPix, middleMcpPix, thumbPix, indexPix);

                // 3D depth heuristic
                glm::vec2 wristXY(wrist.x, wrist.y);
                glm::vec2 indexXY(indexTip.x, indexTip.y);

                float currentLengthMeters = glm::distance(wristXY, indexXY);
                const float MAX_FLAT_LENGTH = 0.18f;

                float ratio = glm::clamp(currentLengthMeters / MAX_FLAT_LENGTH, 0.0f, 1.0f);
                float zAngle = std::acos(ratio);
                float zOffset = -std::sin(zAngle) * MAX_FLAT_LENGTH;

                indexTip.z += zOffset;
                thumbTip.z += zOffset;

                if (currentlyPinching) {
                    thumbTip = indexTip;
                }

                // World transform
                glm::quat headRotation;
                {
                    std::lock_guard lock(m_state->imuMutex);
                    headRotation = m_state->headRotation;
                }

                glm::vec3 slamPos;
                {
                    std::lock_guard lock(m_state->slamMtx);
                    slamPos = m_state->slamPosition;
                }

                // Map all 21 anatomical joints to world space
                for (size_t i = 0; i < Core::kHandLandmarkCount; i++) {
                    calculatedWorldSkeleton[i] = slamPos + (headRotation * localSkeleton[i]);
                }

                calculatedWorldThumb = calculatedWorldSkeleton[4];
                calculatedWorldPointer = calculatedWorldSkeleton[8];
                calculatedWorldWrist = calculatedWorldSkeleton[0];
                validWorldPointer = true;
            } else {
                m_pinchDetector.Reset();
            }

            uint64_t latency = (SDL_GetTicks() - startTime);

            {
                std::lock_guard lock(m_state->handMutex);
                m_state->worldSkeleton = calculatedWorldSkeleton;
                m_state->hasSkeleton = validWorldPointer;
                m_state->worldPointer = calculatedWorldPointer;
                m_state->worldWrist = calculatedWorldWrist;
                m_state->isPointerActive = validWorldPointer;
                m_state->worldThumb = calculatedWorldThumb;
            }
            m_state->isPinching.store(currentlyPinching);
            m_state->inferenceLatency.store(latency);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    SDL_Log("[HandTracking] Hand Tracking Thread Stopped!");
}
}  // namespace Perception
