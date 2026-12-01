#ifndef GAME_UI_CORE_UIREFLOW_H
#define GAME_UI_CORE_UIREFLOW_H

#include "common/types.h"

// Wii: UIReflow, a batch of changes to Flash objects (position, size, visibility, tweens) that
// a UI target sends at once. Targets embed one (BBHTarget at +0xC0). Its fields are not known
// yet, so it has no size here: keep it the last member of a class that embeds it.
class UIReflow {
public:
    void ResetVisibility(const char *name, bool visible); // 0x27CD58
};

#endif
