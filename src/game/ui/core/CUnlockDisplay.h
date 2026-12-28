#ifndef GAME_UI_CORE_CUNLOCKDISPLAY_H
#define GAME_UI_CORE_CUNLOCKDISPLAY_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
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
class CUnlockDisplay {
public:
    u8 pad_0x0[0x350];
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
    u8 pad_0x478[0x24];
    EVec3 mCameraPos;                      // 0x49c  ManualCameraPos
    int mDirectLightFlag[4];               // 0x4a8  SetDirectLightDir's bool, by light
    EVec3 mDirectLightDir[4];              // 0x4b8  SetDirectLightDir, normalised
    // vptr 0x4e8

    virtual ~CUnlockDisplay();
    void Update(); // 0x33D0E0
    // Wii's names.
    void SetDisplayBox(f32 left, f32 top, f32 right, f32 bottom); // 0x34F8A8
    void ManualCameraPos(f32 x, f32 y, f32 z);                     // 0x34F918
    void SetDirectLight(f32 r, f32 g, f32 b, int light);          // 0x34F928
    void SetAmbientLight(f32 r, f32 g, f32 b);                    // 0x34F980
    void SetMultiColorNumber(int number);                         // 0x34F9B8
};

#endif
