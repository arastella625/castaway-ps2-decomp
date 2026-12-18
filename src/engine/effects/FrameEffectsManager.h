#ifndef ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H
#define ENGINE_EFFECTS_FRAMEEFFECTSMANAGER_H

#include "common/types.h"

// Wii: FrameEffectsManager, the full-screen effects (depth of field and others) the camera
// director owns. 0xC bytes: CameraDirector's constructor allocates that much. Only what is
// called so far; game/ui/targets/tsc5/CHouseSelectMap.cpp still has its own copy from before
// this header.
class FrameEffectsManager {
public:
    u32 pad_0x0[3];

    void Init(); // 0x3E86E0
};

#endif
