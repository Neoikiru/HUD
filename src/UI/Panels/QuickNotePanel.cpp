#include <memory>
#include <string>

#include "UI/PanelRegistry.hpp"

namespace UI {

class QuickNotePanel : public SpatialPanel {
   public:
    static PanelMeta Meta() { return {"quick_note", "Quick Note", "Tools", /*singleton=*/false}; }

    QuickNotePanel(std::shared_ptr<Rendering::SpatialUIManager> uiManager, const PanelContext& ctx)
        : SpatialPanel(std::move(uiManager), "Quick Note", 420, 410) {
        (void)ctx;
        static int s_noteCounter = 0;
        int noteIndex = ++s_noteCounter;
        float xOffset = ((noteIndex % 3) - 1) * 0.35f;
        float yOffset = 0.15f + ((noteIndex / 3) % 2) * 0.20f;

        transform.position = glm::vec3(xOffset, yOffset, -1.15f);
        transform.scale = glm::vec3(0.24f, 0.24f, 1.0f);
        setLockMode(LockMode::World);

        AddHeader("Note #" + std::to_string(noteIndex));
        AddText("Dynamic panel.\nToggle lock mode below!");
        AddSeparator();
        AddLockToggle();
        AddCloseButton("Close");
    }
};

REGISTER_HUD_PANEL(QuickNotePanel);

}  // namespace UI
