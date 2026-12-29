#ifndef GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H
#define GAME_UI_TARGETS_TSC5_CHOUSESELECTMAP_H

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/types.h"
#include "common/EVec3.h"
#include "game/cas/Fader.h"
#include "game/simulator/core/Lot.h"

class ERC;
class ERAnim;
class ERCharacter;
class ERLevel;
class EInstance;
class ERModel;
class EAnimController;
class ISimsObjectModel;

// Wii: ObjAnimDef, a model and the animation to play on it. The two getters' offsets are the
// Wii's; CHouseSelectMap leaves 0x20 bytes for one.
struct ObjAnimDef {
    u32 mModelID;     // 0x00
    u32 pad_0x4;
    u32 mAnimationID; // 0x08
    u32 pad_0xc[5];

    void SetModelID(u32 id) { mModelID = id; }
    void SetAnimationID(u32 id) { mAnimationID = id; }
};

// Wii: CHouseSelectMap, the island map behind the main menu. With the new main menu it shows the
// lots in turn, each from a fixed camera with its time of day running fast; with the old one it
// shows the "worldmap" dataset. PS2 offsets are the Wii's plus 8 from 0x64 on. Field names ours,
// except those of the Wii functions that read them.
class CHouseSelectMap {
public:
    // One row of the table the slideshow goes through, 0x1C bytes.
    struct LotCamera {
        int mLot;      // 0x00
        EVec3 mEye;    // 0x04
        EVec3 mTarget; // 0x10
    };
    static LotCamera s_lots[]; // 0x5115C8  Wii's name

    class ESimsCam *mCamera; // 0x00  owned
    int mNumLots;            // 0x04  of s_lots: 26, or 0 with the old main menu
    int mLot;                // 0x08  an index into s_lots
    ERLevel *mLevel;         // 0x0c  the shown lot's level, once loaded
    u32 mLevelID;            // 0x10
    GameTime mTime;          // 0x14
    ERModel *mModel;         // 0x18  the old main menu's model, its animation and character
    ERAnim *mAnim;           // 0x1c
    ERCharacter *mCharacter; // 0x20
    EInstance *mInstance;    // 0x24  owned; DeallocateCurrentLot deletes it
    ISimsObjectModel *mObjectModel; // 0x28  the same instance
    ObjAnimDef mAnimDef;     // 0x2c
    EAnimController *mAnimController; // 0x4c  mObjectModel's
    f32 mHour;               // 0x50  of the day, below 24
    f32 mTimeSpeed;          // 0x54  game seconds in a second: 1800, or 600 with the new menu
    f32 mTimeStep;           // 0x58  what the last Update added: seconds, or hours with the old menu
    u32 mDatasetID;          // 0x5c  the shown lot's dataset
    bool mPlaying;           // 0x60  time and the animations stand still without it
    int mLevelPending;       // 0x64  Wii +0x61, a byte: the level is loading
    int mDatasetPending;     // 0x68  Wii +0x62, a byte: the dataset is
    int mSlideshowState;     // 0x6c  0 showing, 1 fading out, 2 to 3 loading, 4 fading in
    f32 mShowTime;           // 0x70  seconds until the next lot
    int mNextLot;            // 0x74
    ERLevel *mNextLevel;     // 0x78  Wii +0x70: the slideshow's next lot
    u32 mNextLevelID;        // 0x7c  Wii +0x74
    u32 mNextDatasetID;      // 0x80  Wii +0x78
    Fader mFader;            // 0x84
    int mNextLevelPending;   // 0x94  Wii +0x8C, a byte
    int mNextDatasetPending; // 0x98  Wii +0x8D, a byte
    int mSlideshowPaused;    // 0x9c  Wii +0x8E, a byte there; PS2 stores a word (MMSTarget)

    // Inlined in MMSTarget's constructor.
    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    CHouseSelectMap(); // 0x2C4258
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
    void UpdateController();   // 0x2E1010, empty as on Wii
    void UpdateNextLotLoad();  // 0x2C51F0
    inline void ResetToNextLot(); // a function on Wii
    void Draw(ERC *rc); // 0x2C57E8
};

#endif
