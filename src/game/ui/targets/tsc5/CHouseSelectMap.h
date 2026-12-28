#ifndef GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H
#define GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H

#include "common/types.h"

class ERC;
class HouseSelectLevelObject;

// Wii: CHouseSelectMap, the island map the house selection screens draw. Only what callers use.
class CHouseSelectMap {
public:
    class ESimsCam *mCamera; // 0x00  owned
    u32 pad_0x4[2];
    void *mLevel;           // 0x0c  the shown lot's level, once loaded. Names ours.
    u32 mLevelID;           // 0x10
    u8 pad_0x14[0x10];
    HouseSelectLevelObject *field_0x24; // 0x24  owned; DeallocateCurrentLot deletes it
    int field_0x28;         // 0x28
    u8 pad_0x2c[0x30];
    u32 mDatasetID;         // 0x5c  its dataset
    u32 pad_0x60;
    int mLevelPending;      // 0x64  Wii +0x61, a byte: the level is loading
    int mDatasetPending;    // 0x68  Wii +0x62, a byte: the dataset is
    u8 pad_0x6c[0xc];
    void *mNextLevel;       // 0x78  Wii +0x70: the slideshow's next lot
    u32 mNextLevelID;       // 0x7c  Wii +0x74
    u32 mNextDatasetID;     // 0x80  Wii +0x78
    u8 pad_0x84[0x10];
    int mNextLevelPending;  // 0x94  Wii +0x8C, a byte
    int mNextDatasetPending; // 0x98  Wii +0x8D, a byte
    int mSlideshowPaused; // 0x9c  Wii +0x8E, a byte there; PS2 stores a word (MMSTarget)

    void PauseSlideshow() { mSlideshowPaused = 1; }
    void UnpauseSlideshow() { mSlideshowPaused = 0; }

    ~CHouseSelectMap(); // 0x2C4618
    static void operator delete(void *block);
    // Wii's names.
    bool UpdateLoad();       // 0x2E0F48, false while the dataset or the level is loading
    void DeallocateNextLot(); // 0x2E0ED8
    void DeallocateCurrentLot(); // 0x2C46F0
    void Reset();            // 0x2C4850
    void Update();      // 0x2C4CA0
    void Draw(ERC *rc); // 0x2C57E8
};

#endif
