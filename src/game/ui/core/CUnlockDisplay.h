#ifndef GAME_UI_CORE_CUNLOCKDISPLAY_H
#define GAME_UI_CORE_CUNLOCKDISPLAY_H

#pragma interface

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ELights.h"

class EAnimController;
class EIStaticModel;
class ERC;
class ERModel;
class EResource;
class ESim;

// Wii: CUnlockDisplayObject, one model of a display, in a list. The constructor (0x33DF48) is not
// written yet. PS2 vtable 0x4DA2B8, stored after the fields.
class CUnlockDisplayObject {
public:
    CUnlockDisplayObject *mNext; // 0x00
    int mType;                   // 0x04  1 here, 2 in CUnlockDisplayObjectSim. Name ours
    int mState;                  // 0x08  what Update does next; 0 has asked for nothing yet. Name ours
    int mVisible;                // 0x0c  Draw does nothing until Update sets it. Name ours
    EAnimController *mController; // 0x10
    ERModel *mModel;             // 0x14
    int mMultiColorIndex;        // 0x18  starts at -1
    EIStaticModel *mInstance;    // 0x1c
    EResource *mAnim;            // 0x20
    EMat4 *mMatrix;              // 0x24
    f32 mRadius;                 // 0x28  Wii: GetRadius
    u32 mModelID;                // 0x2c  Wii: SetModelID
    u32 mCharacterID;            // 0x30  Wii: SetCharacterID
    u32 mAnimationID;            // 0x34  Wii: SetAnimationID
    u32 mAnimationLoops;         // 0x38  Wii: SetAnimationLoops
    EVec3 mPos;                  // 0x3c  Wii: GetPos
    EVec3 mRot;                  // 0x48  Wii: GetRot
    EVec3 mRotAdd;               // 0x54  Wii: SetRotAdd
    EVec3 mCenter;               // 0x60  Wii: GetCenter
    int field_0x6c;              // 0x6c
    int mTrigger;                // 0x70  Wii: SetTrigger
    int mReady;                  // 0x74  Wii: IsReady
    int mDone;                   // 0x78  Wii: IsDone
    int mDrawn;                  // 0x7c  Draw sets it. Name ours
    int mNotAnimated;            // 0x80  no character or no animation. Name ours

    CUnlockDisplayObject();          // 0x33DF48
    virtual ~CUnlockDisplayObject(); // 0x34FBF8, not written: EAnimController has no Shutdown yet
    virtual void Draw(ERC *erc);     // 0x33E508
    virtual void Setup();            // 0x34FDB0
    virtual bool ServiceDataReady(); // 0x34FD18

    void Update();                      // 0x33E078
    int IsActive();                     // 0x34FE30
    void SetMultiColorIndex(int index); // 0x34FE50
    int IsReady() { return mReady; }
    int IsDone() { return mDone; }
    f32 GetRadius() { return mRadius; }
    void SetTrigger() { mTrigger = 1; }
    // Wii: functions, inlined on PS2 (CUnlockDisplay::Draw).
    EVec3 GetPos() { return mPos; }
    EVec3 GetRot() { return mRot; }
    EVec3 GetCenter() { return mCenter; }
};

// Wii: CUnlockDisplayObjectSim, a display's Sim. PS2 vtable 0x4DA288.
class CUnlockDisplayObjectSim : public CUnlockDisplayObject {
public:
    int field_0x88; // 0x88
    ESim *mSim;     // 0x8c

    CUnlockDisplayObjectSim();          // 0x34FED0
    virtual ~CUnlockDisplayObjectSim(); // 0x33E620, not written: it contains the base's
    virtual void Draw(ERC *erc);        // 0x33E770
    virtual void Setup();               // 0x34FFC0
    virtual bool ServiceDataReady();    // 0x34FF20
};

// Wii: CUnlockDisplay, one 3D model in the UI (UI3D owns them). The vptr's place is from its
// deletes.
// What SetupForObject shows: three resource ids and a word UI3D leaves 0. The Wii passes an
// ObjectDefinition, which the PS2's caller never has. Name ours.
struct UnlockDisplayObjects {
    u32 mIds[3]; // 0x0
    u32 mFlags;  // 0xc
};

class CUnlockDisplay {
public:
    E3DWindow mWindow;                     // 0x000  Draw's view of the objects. Name ours
    ELights mLights;                       // 0x350  SetAmbientLight, SetDirectLight
    int mState;                            // 0x448  names ours, from here to mRadius
    int mSetUp;                            // 0x44c  state 0 waits for it
    int mAllDone;                          // 0x450
    int mRunning;                          // 0x454
    int mSkipObjects;                      // 0x458  Update leaves the objects alone while set
    int mFinished;                         // 0x45c
    f32 mRadius;                           // 0x460  the largest of the objects'
    class CUnlockDisplayObject *mObjects;  // 0x464  a list through each object's first word
    f32 mBoxLeft;                          // 0x468  SetDisplayBox; names ours
    f32 mBoxTop;                           // 0x46c
    f32 mBoxRight;                         // 0x470
    f32 mBoxBottom;                        // 0x474
    u8 pad_0x478[0x18];
    int field_0x490;                       // 0x490  how many objects, and how many of them Sims,
    int field_0x494;                       // 0x494  when mSetUp is 2 (0x33CDA8)
    f32 mCameraScale;                      // 0x498  Draw divides the camera's distance by it. Name ours
    EVec3 mCameraPos;                      // 0x49c  ManualCameraPos
    int mDirectLightFlag[4];               // 0x4a8  SetDirectLightDir's bool, by light
    EVec3 mDirectLightDir[4];              // 0x4b8  SetDirectLightDir, normalised
    // vptr 0x4e8

    CUnlockDisplay(); // 0x33CAF8
    virtual ~CUnlockDisplay();
    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void SetupForObject(const UnlockDisplayObjects *objects, const EVec3 &a, const EVec3 &b,
                        const EVec3 &c); // 0x33CEC0
    void Update(); // 0x33D0E0
    void Draw(ERC *rc); // 0x33D298, Wii's name
    // Wii's names.
    void SetDisplayBox(f32 left, f32 top, f32 right, f32 bottom); // 0x34F8A8
    void ManualCameraPos(f32 x, f32 y, f32 z);                     // 0x34F918
    void SetDirectLight(f32 r, f32 g, f32 b, int light);          // 0x34F928
    void SetDirectLightDir(EVec3 dir, bool flag, int light);      // 0x34FA08
    void SetAmbientLight(f32 r, f32 g, f32 b);                    // 0x34F980
    void SetMultiColorNumber(int number);                         // 0x34F9B8
} __attribute__((aligned(16))); // 0x4f0 bytes (UI3D::AddEntry)

#endif
