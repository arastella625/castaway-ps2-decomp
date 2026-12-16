#ifndef GAME_PLUMBBOB_H
#define GAME_PLUMBBOB_H

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"

class ERC;
class ERModel;
class ELevelDrawData;
class PlumbBobOwner;
struct EOrderTableData;

// Wii: Physics, a point that moves. The names are its setters'.
class Physics {
public:
    EVec3 mPos;          // 0x00  Wii: PhysicsGetPos (DirectInteractor::GetInteractorInfo)
    EVec3 mVelocity;     // 0x0c
    EVec3 mAcceleration; // 0x18
    f32 mDrag;           // 0x24
    f32 mMaxVelocity;    // 0x28
    u32 pad_0x2c;

    const EVec3 &PhysicsGetPos() const { return mPos; }
    void PhysicsSetDrag(f32 drag) { mDrag = drag; }
    void PhysicsSetVelocity(const EVec3 &velocity) { mVelocity = velocity; }
    void PhysicsSetMaxVelocity(f32 velocity) { mMaxVelocity = velocity; }
    void PhysicsSetAcceleration(const EVec3 &acceleration) { mAcceleration = acceleration; }
};

// Wii: ELights, a set of lights for drawing one thing. SetPlayerColor fills the two colours.
class ELights {
public:
    EVec3 mAmbient; // 0x00  Name ours
    u32 pad_0xc;
    EVec3 mColor;   // 0x10  Name ours
    u8 pad_0x1c[0xd4];
};

// Wii: PlumbBobParms, the marker's tuning values. Only what is read; the names are ours.
struct PlumbBobParms {
    EVec3 mColor;             // 0x00
    u32 pad_0xc[2];
    f32 mHeight;              // 0x14  PlumbBobModel::mHeight
    f32 mAmbient;             // 0x18  the ambient light's share of the colour
    u8 pad_0x1c[0x24];
    f32 mReleaseVelocity;     // 0x40  upwards, on entering states 5 and 6
    f32 mReleaseMaxVelocity;  // 0x44
    f32 mReleaseAcceleration; // 0x48
};

// Wii: PlumbBobModel, the marker's model and its shadow.
class PlumbBobModel {
public:
    f32 field_0x0;     // 0x00  scales the width in GetExtents
    f32 field_0x4;     // 0x04
    f32 field_0x8;     // 0x08
    EVec3 mPos;        // 0x0c
    f32 mHeight;       // 0x18
    f32 field_0x1c;    // 0x1c
    int field_0x20;    // 0x20  Wii: two bytes
    int field_0x24;    // 0x24
    ERModel *mModel;   // 0x28
    ERModel *mShadow;  // 0x2c
    f32 field_0x30;    // 0x30
    f32 field_0x34;    // 0x34
    int field_0x38;    // 0x38
    u32 pad_0x3c;
    EMat4 mMatrix;     // 0x40

    PlumbBobModel();   // 0x34E718
    ~PlumbBobModel();  // 0x34E770
    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }
    u32 SetModel(u32 id);     // 0x34E7F0
    u32 SetShadow(u32 id);    // 0x34E878
    void DrawShadow(ERC *rc); // 0x34E900
    void Draw(ERC *rc);       // 0x34E9A0
};

// Wii: PlumbBobStackEntry and PlumbBobStack.
struct PlumbBobStackEntry {
    u32 pad_0x0[3];
    int field_0xc; // 0x0c  the constructor clears it
    ~PlumbBobStackEntry() {}
};
class PlumbBobStack {
public:
    int mCount;                   // 0x00  Name ours
    PlumbBobStackEntry mEntry[4]; // 0x04
    void Reset() { mCount = 0; }
};

// Wii: PlumbBob, the marker over the selected Sim (game/unity on Wii). Only what decompiled
// code calls is declared.
class PlumbBob : public Physics {
public:
    ELights mLights;          // 0x30
    u32 pad_0x120[2];
    EVec3 mTargetPos;         // 0x128  Wii: SetTargetPos
    EVec3 field_0x134;        // 0x134
    f32 field_0x140[2];       // 0x140  1 from the constructor
    u32 pad_0x148[3];
    u32 mFlags;               // 0x154  Wii: a BitFlags<Ui>
    int mState;               // 0x158  a PlumbBob_MotionState, 0 to 6
    u32 pad_0x15c[2];
    PlumbBobModel *mModel;    // 0x164
    int field_0x168;          // 0x168
    PlumbBobOwner *mOwner;    // 0x16c  Wii: SetOwner
    PlumbBobStack mStack;     // 0x170
    u8 pad_0x1b4[0x40];       // 0x1b4  Wii: an EOrderTableData

    static PlumbBobParms s_plumbBobParms; // 0x525360

    PlumbBob();  // 0x33A898
    ~PlumbBob(); // 0x34E450
    void SetPlayerColor();          // 0x34E5E0
    static void StartupAll();       // 0x34E2D0
    void Startup();                 // 0x34E380
    void Shutdown();                // 0x34E410
    u32 SetModel(u32 id);           // 0x34E590  the old model's ID
    u32 SetShadow(u32 id);          // 0x34E5B8
    void DrawShadow(ERC *rc);       // 0x34E678
    static void PlumbBobOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x34E288

    // Wii's names. CreateInstance, GetCreateOwner and SetOwner are inlined on PS2.
    static void CreateInstance()
    {
        if (!s_pPlumbBob) {
            s_pPlumbBob = new PlumbBob;
            if (s_pPlumbBob)
                s_pPlumbBob->SetPlayerColor();
        }
    }
    static PlumbBob *Instance(const PlumbBobOwner *owner); // 0x34EAB0  0 unless it's the owner
    static PlumbBobOwner *GetCreateOwner()
    {
        CreateInstance();
        return s_pPlumbBob ? s_pPlumbBob->mOwner : 0;
    }
    static void SetOwner(PlumbBobOwner *owner)
    {
        CreateInstance();
        if (s_pPlumbBob)
            s_pPlumbBob->mOwner = owner;
    }

    // 0x34E330: tests the instance, calls Shutdown, destroys it and clears the pointer, as the
    // Wii's does; ChangeHouseDemolishHouse::Update calls it where the Wii calls ShutdownAll.
    static void ShutdownAll();

    // Wii: GetPlumbob, inlined on PS2 (SimInteractor::OnStop).
    static PlumbBob *GetPlumbob() { return s_pPlumbBob; }
    // Wii: SetState(PlumbBob_MotionState); SimInteractor::OnStop passes 3.
    void SetState(int state); // 0x34E4E0

    static PlumbBob *s_pPlumbBob; // 0x50A6B0
};

// Wii: PlumbBobOwner, the part of an ESimPerson (PS2 +0x4F0) that can hold the marker.
class PlumbBobOwner {
public:
    void GrabPlumbBob(PlumbBobOwner *owner) const; // 0x34EB28
};

#endif
