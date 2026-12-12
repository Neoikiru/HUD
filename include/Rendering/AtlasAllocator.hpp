#pragma once

#include <optional>

namespace Rendering {

struct AtlasRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// Pure shelf/row packer for the UI Master Atlas (no OpenGL/ImGui dependency).
class AtlasAllocator {
   public:
    explicit AtlasAllocator(int atlasSize = 2048) : m_atlasSize(atlasSize) {}

    std::optional<AtlasRect> Allocate(int width, int height) {
        if (width <= 0 || height <= 0 || width > m_atlasSize || height > m_atlasSize) {
            return std::nullopt;
        }

        if (m_currentX + width > m_atlasSize) {
            m_currentX = 0;
            m_currentY += m_rowHeight;
            m_rowHeight = 0;
        }

        if (m_currentY + height > m_atlasSize) {
            return std::nullopt;
        }

        AtlasRect rect{m_currentX, m_currentY, width, height};
        m_currentX += width;
        if (height > m_rowHeight) {
            m_rowHeight = height;
        }
        return rect;
    }

    void Reset() {
        m_currentX = 0;
        m_currentY = 0;
        m_rowHeight = 0;
    }

    int GetAtlasSize() const { return m_atlasSize; }

   private:
    int m_atlasSize;
    int m_currentX = 0;
    int m_currentY = 0;
    int m_rowHeight = 0;
};

}  // namespace Rendering
