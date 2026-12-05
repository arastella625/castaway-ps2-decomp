#ifndef ENGINE_UTILITY_ECONTROLLER_H
#define ENGINE_UTILITY_ECONTROLLER_H

#include "common/types.h"

// Wii: EController, one pad's commands and the filters that hide them from lower layers.
// Only what the decompiled functions use is declared. game/simulator/core2/cSimulator.cpp
// has its own view of the class from before this header.
class EController {
public:
    // A filter at a priority; returns its handle, 0 when none was free.
    u32 AddFilter(u32 a, const char *name, int priority); // 0x462CF0
    void RemoveFilter(u32 handle);                        // 0x462E08
    void AddCmdToFilter(u32 handle, u32 cmd);             // 0x462EE8
    // Wii's names; SocialModeInteractor::OnStart calls both at the same places.
    void RemoveCmdFromFilter(u32 handle, u32 cmd);        // 0x462F38
    void RemoveBtnFromFilter(u32 handle, u32 btn);        // 0x462FD0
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
