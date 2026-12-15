#include "Core/InteractionBridge.hpp"

#include <imgui.h>

#include <cfloat>
#include <limits>

namespace Core {

namespace {

template <typename PtrVec>
bool UpdateImpl(std::shared_ptr<SharedState> state, const PtrVec& items, bool& lastButtonDown) {
    glm::vec3 headPos;
    glm::vec3 fingerTipPos;
    bool isPointerActive = false;
    bool isPinching = state->isPinching.load();

    // Get finger tip position
    {
        std::lock_guard lock(state->handMutex);
        fingerTipPos = state->worldPointer;
        isPointerActive = state->isPointerActive;
    }

    // Get head position
    {
        std::lock_guard lock(state->slamMtx);
        headPos = state->slamPosition;
    }

    ImGuiIO& io = ImGui::GetIO();

    if (!isPointerActive) {
        if (lastButtonDown) {
            io.AddMouseButtonEvent(0, false);
            lastButtonDown = false;
        }
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        return false;
    }

    glm::vec3 rayOrigin = headPos;
    glm::vec3 rayVec = fingerTipPos - headPos;
    if (glm::dot(rayVec, rayVec) < 1e-8f) {
        if (lastButtonDown) {
            io.AddMouseButtonEvent(0, false);
            lastButtonDown = false;
        }
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        return false;
    }
    glm::vec3 rayDir = glm::normalize(rayVec);

    float closestT = std::numeric_limits<float>::max();
    bool hasHit = false;
    float bestPixelX = 0.0f;
    float bestPixelY = 0.0f;

    // Check for closest panel hit (supports World and Body lock modes)
    for (const auto& itemPtr : items) {
        auto* panel = dynamic_cast<UI::SpatialPanel*>(itemPtr.get());
        if (!panel || !panel->isVisible()) continue;

        UI::LockMode lockMode = panel->getLockMode();
        if (lockMode == UI::LockMode::Head) continue;

        // Body-locked panels follow headPos (SLAM translation) while staying fixed in world orientation
        glm::vec3 planeCenter =
            (lockMode == UI::LockMode::Body) ? (headPos + panel->transform.position) : panel->transform.position;
        glm::quat planeRot = panel->transform.rotation;

        // Rotate normal to match panel tilt
        glm::vec3 planeNormal = planeRot * glm::vec3(0.0f, 0.0f, 1.0f);

        float denominator = glm::dot(rayDir, planeNormal);

        // Skip if parallel or facing away
        if (denominator > -0.0001f) continue;

        glm::vec3 p0l0 = planeCenter - rayOrigin;
        float t = glm::dot(p0l0, planeNormal) / denominator;

        if (t > 0.0f && t < closestT) {
            glm::vec3 hitPoint3D = rayOrigin + (rayDir * t);

            // Transform hit point to local space
            glm::vec3 offset = hitPoint3D - planeCenter;
            glm::vec3 localHit = glm::inverse(planeRot) * offset;

            // Apply scale
            float localX = localHit.x / panel->transform.scale.x;
            float localY = localHit.y / panel->transform.scale.y;

            // Check boundaries
            if (localX >= -1.0f && localX <= 1.0f && localY >= -1.0f && localY <= 1.0f) {
                ImVec2 atlasPos = panel->GetAtlasPos();
                ImVec2 panelSize = panel->GetPanelSize();

                // Convert to ImGui pixels
                bestPixelX = atlasPos.x + ((localX + 1.0f) * 0.5f) * panelSize.x;
                bestPixelY = atlasPos.y + ((1.0f - localY) * 0.5f) * panelSize.y;
                closestT = t;
                hasHit = true;
            }
        }
    }

    if (hasHit) {
        io.AddMousePosEvent(bestPixelX, bestPixelY);
        if (isPinching != lastButtonDown) {
            io.AddMouseButtonEvent(0, isPinching);
            lastButtonDown = isPinching;
        }
        return true;
    }

    if (lastButtonDown) {
        io.AddMouseButtonEvent(0, false);
        lastButtonDown = false;
    }
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    return false;
}

}  // namespace

bool InteractionBridge::Update(std::shared_ptr<SharedState> state,
                               const std::vector<std::unique_ptr<UI::SpatialObject>>& objects) {
    return UpdateImpl(std::move(state), objects, m_lastButtonDown);
}

bool InteractionBridge::Update(std::shared_ptr<SharedState> state,
                               const std::vector<std::unique_ptr<UI::SpatialPanel>>& panels) {
    return UpdateImpl(std::move(state), panels, m_lastButtonDown);
}

}  // namespace Core
