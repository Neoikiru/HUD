#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <vector>

namespace Rendering {

inline constexpr uint32_t kInvalidAtlasHandle = 0;

struct AtlasRect {
    uint32_t handle = kInvalidAtlasHandle;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// Pure 2D Guillotine rectangle allocator with Free() and free-rect coalescing.
// No OpenGL/ImGui dependencies so it can be unit-tested headlessly.
class AtlasAllocator {
   public:
    explicit AtlasAllocator(int atlasSize = 2048) : m_atlasSize(atlasSize) { Reset(); }

    std::optional<AtlasRect> Allocate(int width, int height) {
        if (width <= 0 || height <= 0 || width > m_atlasSize || height > m_atlasSize) {
            return std::nullopt;
        }

        // Best-area fit (tie-break by top-most, then left-most)
        int bestIdx = -1;
        int bestArea = std::numeric_limits<int>::max();

        for (int i = 0; i < static_cast<int>(m_freeRects.size()); ++i) {
            const auto& r = m_freeRects[i];
            if (r.width >= width && r.height >= height) {
                int area = r.width * r.height;
                if (area < bestArea ||
                    (area == bestArea && (r.y < m_freeRects[bestIdx].y ||
                                          (r.y == m_freeRects[bestIdx].y && r.x < m_freeRects[bestIdx].x)))) {
                    bestArea = area;
                    bestIdx = i;
                }
            }
        }

        if (bestIdx < 0) {
            return std::nullopt;
        }

        FreeRect chosen = m_freeRects[bestIdx];
        m_freeRects.erase(m_freeRects.begin() + bestIdx);

        // Guillotine split: right strip of allocated height + bottom strip of full chosen width
        int rightW = chosen.width - width;
        int bottomH = chosen.height - height;
        if (rightW > 0) {
            m_freeRects.push_back({chosen.x + width, chosen.y, rightW, height});
        }
        if (bottomH > 0) {
            m_freeRects.push_back({chosen.x, chosen.y + height, chosen.width, bottomH});
        }

        uint32_t handle = m_nextHandle++;
        AtlasRect allocated{handle, chosen.x, chosen.y, width, height};
        m_allocated[handle] = allocated;
        return allocated;
    }

    bool Free(uint32_t handle) {
        auto it = m_allocated.find(handle);
        if (it == m_allocated.end()) {
            return false;
        }

        const AtlasRect rect = it->second;
        m_allocated.erase(it);
        m_freeRects.push_back({rect.x, rect.y, rect.width, rect.height});
        CoalesceFreeRects();
        return true;
    }

    void Reset() {
        m_freeRects.clear();
        m_allocated.clear();
        m_nextHandle = 1;
        if (m_atlasSize > 0) {
            m_freeRects.push_back({0, 0, m_atlasSize, m_atlasSize});
        }
    }

    int GetAtlasSize() const { return m_atlasSize; }
    size_t GetAllocatedCount() const { return m_allocated.size(); }

   private:
    struct FreeRect {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
    };

    void CoalesceFreeRects() {
        bool merged = true;
        while (merged) {
            merged = false;
            for (size_t i = 0; i < m_freeRects.size() && !merged; ++i) {
                for (size_t j = i + 1; j < m_freeRects.size(); ++j) {
                    auto& a = m_freeRects[i];
                    auto& b = m_freeRects[j];

                    // Horizontal merge (same y and height, touching on x)
                    if (a.y == b.y && a.height == b.height) {
                        if (a.x + a.width == b.x) {
                            a.width += b.width;
                            m_freeRects.erase(m_freeRects.begin() + static_cast<std::ptrdiff_t>(j));
                            merged = true;
                            break;
                        }
                        if (b.x + b.width == a.x) {
                            a.x = b.x;
                            a.width += b.width;
                            m_freeRects.erase(m_freeRects.begin() + static_cast<std::ptrdiff_t>(j));
                            merged = true;
                            break;
                        }
                    }

                    // Vertical merge (same x and width, touching on y)
                    if (a.x == b.x && a.width == b.width) {
                        if (a.y + a.height == b.y) {
                            a.height += b.height;
                            m_freeRects.erase(m_freeRects.begin() + static_cast<std::ptrdiff_t>(j));
                            merged = true;
                            break;
                        }
                        if (b.y + b.height == a.y) {
                            a.y = b.y;
                            a.height += b.height;
                            m_freeRects.erase(m_freeRects.begin() + static_cast<std::ptrdiff_t>(j));
                            merged = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    int m_atlasSize;
    uint32_t m_nextHandle = 1;
    std::vector<FreeRect> m_freeRects;
    std::unordered_map<uint32_t, AtlasRect> m_allocated;
};

}  // namespace Rendering
