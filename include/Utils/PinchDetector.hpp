#pragma once

#include <algorithm>
#include <glm/glm.hpp>

namespace Utils {

class PinchDetector {
   public:
    PinchDetector(float engageRatio = 0.35f, float releaseRatio = 0.45f)
        : m_engageRatio(engageRatio), m_releaseRatio(releaseRatio) {}

    // Computes scale-invariant pinch state with hysteresis from 2D landmarks.
    bool Update(const glm::vec2& wrist, const glm::vec2& middleMcp, const glm::vec2& thumbTip,
                const glm::vec2& indexTip) {
        float handScale = std::max(glm::distance(wrist, middleMcp), 1.0f);
        float pinchRatio = glm::distance(thumbTip, indexTip) / handScale;
        float threshold = m_isPinching ? m_releaseRatio : m_engageRatio;
        m_isPinching = (pinchRatio < threshold);
        return m_isPinching;
    }

    void Reset() { m_isPinching = false; }
    bool IsPinching() const { return m_isPinching; }

   private:
    float m_engageRatio;
    float m_releaseRatio;
    bool m_isPinching = false;
};

}  // namespace Utils
