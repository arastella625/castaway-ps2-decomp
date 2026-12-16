#ifndef ENGINE_UTILITY_ECONTROLLER_H
#define ENGINE_UTILITY_ECONTROLLER_H

#include "common/types.h"

// A stick or pressure pair; Clear zeroes y before x.
struct EControllerAxis {
    f32 x;
    f32 y;
};

// Wii: EControllerData, a pad's state for one frame. Offsets from Clear, which writes every
// field placed here. Two of everything from 0x28: one per analog stick. The Wii keeps bytes at
// 0x68-0x6B and floats after them, so only the PS2 shape is placed for 0x68-0x77.
class EControllerData {
public:
    u32 field_0x0;               // 0x00
    u32 field_0x4;               // 0x04
    u32 field_0x8;               // 0x08
    u32 field_0xc;               // 0x0C
    u32 mHeldA;                  // 0x10  ~0 after a clear that drops held buttons, else 0
    u32 mHeldB;                  // 0x14  as 0x10
    u32 field_0x18;              // 0x18
    u32 field_0x1c;              // 0x1C
    u32 field_0x20;              // 0x20
    u32 field_0x24;              // 0x24
    EControllerAxis mAxisA[2];   // 0x28
    EControllerAxis mAxisB[2];   // 0x38
    EControllerAxis mAxisC[2];   // 0x48
    EControllerAxis mAxisD[2];   // 0x58
    struct {
        u32 a;
        u32 b;
    } mStickState[2];            // 0x68
    u32 field_0x78;              // 0x78
    u32 mBitsA;                  // 0x7C  cleared one bit at a time
    u32 mBitsB;                  // 0x80

    void Clear(bool keepHeld); // 0x458CF0
};

// Wii: EBtnToCmdAssoc, one entry of a controller's sorted command table: a command and the
// buttons that trigger it. A command can have several entries.
struct EBtnToCmdAssoc {
    u32 mCmd;     // 0x0
    u32 mButtons; // 0x4

    // bsearch's comparison: the command against the key.
    static int CompareControllerCommandToKey(const void *a, const void *b);
};

// Wii: EControllerFilter, a layer that hides some buttons from the layers below it. The
// filters are kept sorted by priority.
struct EControllerFilter {
    u32 mId;         // 0x0: 0 for none
    u32 mPriority;   // 0x4
    u32 mButtonMask; // 0x8
};

// Wii: EController, one pad's commands and the filters that hide them from lower layers.
// The Wii offsets are 4 higher up to the filters: its vptr is at +0. Only what the
// decompiled functions use is declared. game/simulator/core2/cSimulator.cpp has its own view
// of the class from before this header.
class EController {
public:
    u32 field_0x0;
    int mFlag0 : 1;                      // 0x04, bit 0
    int mKeepHeld : 1;                   // bit 1: passed to EControllerData::Clear
    int mFlags : 30;
    int mNumFilters;                     // 0x08
    EControllerFilter mFilters[31];      // 0x0C
    u8 pad_0x180[0x24];
    EBtnToCmdAssoc *mCmdTable;           // 0x1A4: sorted by command
    int mCmdTableSize;                   // 0x1A8
    u8 pad_0x1ac[0x54];
    EControllerData *mData;              // 0x200

    // A filter at a priority; returns its handle, 0 when none was free.
    u32 AddFilter(u32 buttonMask, const char *name, int priority); // 0x462CF0
    void RemoveFilter(u32 handle);                        // 0x462E08
    void AddCmdToFilter(u32 handle, u32 cmd);             // 0x462EE8
    // Wii's names; SocialModeInteractor::OnStart calls both at the same places.
    void RemoveCmdFromFilter(u32 handle, u32 cmd);        // 0x462F38
    void AddBtnToFilter(u32 handle, u32 buttons);
    void RemoveBtnFromFilter(u32 handle, u32 buttons);    // 0x462FD0
    u32 GetCmdButtonMask(u32 cmd);
    int GetFilterIndex(u32 handle);
    u32 GetBtnDownMask(u32 handle);                       // 0x4631D0
    u32 GetBtnPressedMask(u32 handle);                    // 0x463330  Wii's name, by GetCmdPressed
    int GetBtnResultAny(u32 buttons, bool a, u32 mask);   // 0x462B48
    int GetCmdResult(u32 cmd, u32 a, u32 b, bool c);      // 0x462BB8

    f32 GetStick(int stick, int axis, u32 handle);        // 0x4629A8, Wii's name

    // Wii keeps GetCmdDown as a function (in game/cas); PS2 inlines it
    // (NumericalInputSpinner::Update). The Wii calls GetBtnDownMask twice.
    int GetCmdDown(u32 cmd, u32 handle)
    {
        return GetCmdResult(cmd, GetBtnDownMask(handle), GetBtnDownMask(handle), false);
    }
    // GetCmdDown's twin for a new press (TheSimsSimsIntroMovieState::Update).
    int GetCmdPressed(u32 cmd, u32 handle)
    {
        u32 pressed = GetBtnPressedMask(handle);
        return GetCmdResult(cmd, pressed, GetBtnDownMask(handle), false);
    }
};

#endif
