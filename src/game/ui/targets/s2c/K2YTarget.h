#ifndef GAME_UI_TARGETS_S2C_K2YTARGET_H
#define GAME_UI_TARGETS_S2C_K2YTARGET_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: K2YTarget, the on-screen keyboard in s2c ("K2Y"). PS2 vtable 0x4CE4A0: the destructor
// (0x2A53D8) stores it at +0x84 and its CasListener vtable (0x4CE438, which overrides only the
// destructor) at 0x88 + 4; Update and Draw are UIObjectBase's. The fields are the Wii
// constructor's less 0x1C, with the byte flags as 4-byte bools. Names ours.
class K2YTarget : public UIObjectBase, public CasListener {
public:
    // Wii: K2YTarget::KeyboardInputItem, 0x10 bytes, made with new[]. Its destructor is empty,
    // but declared: delete[] still walks the array (CleanupEntry).
    class KeyboardInputItem {
    public:
        char *field_0x0; // 0x0  from SimsAptMalloc
        char *field_0x4; // 0x4  from SimsAptMalloc
        u8 pad_0x8[0x8];

        ~KeyboardInputItem() {}
    };

    u32 pad_0x90;
    KeyboardInputItem *mEntries; // 0x94  Wii 0xB0
    int mNumEntries;             // 0x98  Wii 0xB4
    u32 pad_0x9c[2];
    bool mScreenLoaded;          // 0xa4  Wii 0xBD: the keyboard screen (0x17) is up
    char *mRouterString;         // 0xa8  Wii 0xC0, from SimsAptMalloc

    // Wii: m_currentEntryPtr, cleared with the entries.
    static KeyboardInputItem *m_currentEntryPtr; // 0x499800

    virtual ~K2YTarget();                                          // 0x2A53D8
    virtual void SetVariable(const char *name, const char *value); // 0x2A5688
    virtual int GetVariable(const char *name);                     // 0x2A5A18, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A5CB8, a u16 *

    void CleanupEntry();        // 0x2A5568
    void CleanupRouterString(); // 0x2BD0B0
};

#endif
