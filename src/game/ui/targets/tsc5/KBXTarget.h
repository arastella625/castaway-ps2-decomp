#ifndef GAME_UI_TARGETS_TSC5_KBXTARGET_H
#define GAME_UI_TARGETS_TSC5_KBXTARGET_H

#include "common/types.h"

class Neighbor;

// Wii: KBXTarget, the on-screen keyboard. Only the functions decompiled so far are declared, as
// plain member functions.
class KBXTarget {
public:
    u32 pad_0x0[0x4b];
    u16 mText[1];  // 0x12c  Wii +0x154, the typed name; its length is not known yet

    // Wii: m_spNeighbor, the Sim being named.
    static Neighbor *m_spNeighbor; // 0x499D70

    void SetVariable(const char *name, const char *value); // 0x2EB0C8
    void EndDialog(bool accepted);                         // 0x2EB278
    void DestroyKeyboard();                                // 0x2EB2E8
    char *GetVariable(const char *name);
    int GetLocalizable(const char *name);
};

#endif
