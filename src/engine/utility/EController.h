#ifndef ENGINE_UTILITY_ECONTROLLER_H
#define ENGINE_UTILITY_ECONTROLLER_H

#include "common/types.h"

// Wii: EControllerData, a pad's state for one frame. Only what callers use is declared.
class EControllerData {
public:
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
    void RemoveCmdFromFilter(u32 handle, u32 cmd);
    void AddBtnToFilter(u32 handle, u32 buttons);
    void RemoveBtnFromFilter(u32 handle, u32 buttons);
    u32 GetCmdButtonMask(u32 cmd);
    int GetFilterIndex(u32 handle);
    u32 GetBtnDownMask(u32 handle);                       // 0x4631D0
    int GetCmdResult(u32 cmd, u32 a, u32 b, bool c);      // 0x462BB8

    // Wii keeps GetCmdDown as a function (in game/cas); PS2 inlines it
    // (NumericalInputSpinner::Update). The Wii calls GetBtnDownMask twice.
    int GetCmdDown(u32 cmd, u32 handle)
    {
        return GetCmdResult(cmd, GetBtnDownMask(handle), GetBtnDownMask(handle), false);
    }
};

#endif
