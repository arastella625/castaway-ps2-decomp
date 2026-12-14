#ifndef GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H
#define GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H

#include "common/types.h"

class ERC;

// Wii: CHouseSelectMap, the island map the house selection screens draw. Only what callers use.
class CHouseSelectMap {
public:
    u8 pad_0x0[0x9c];
    int mSlideshowPaused; // 0x9c  Wii +0x8E, a byte there; PS2 stores a word (MMSTarget)

    void PauseSlideshow() { mSlideshowPaused = 1; }
    void UnpauseSlideshow() { mSlideshowPaused = 0; }

    ~CHouseSelectMap(); // 0x2C4618
    void Update();      // 0x2C4CA0
    void Draw(ERC *rc); // 0x2C57E8
};

#endif
