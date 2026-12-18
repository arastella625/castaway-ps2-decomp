#ifndef ENGINE_UTILITY_EKEYBOARD_H
#define ENGINE_UTILITY_EKEYBOARD_H

#pragma interface

#include "common/types.h"

class EKeyboardEvent;

// Wii: EKeyboard, a keyboard interface that does nothing. PS2 vtable 0x5065F8.
class EKeyboard {
public:
    bool mHeld; // 0x0
    // vptr        0x4

    EKeyboard();                        // 0x4636F8
    virtual void LoadKeyboard();        // 0x463710
    virtual void UnloadKeyboard();      // 0x463718
    virtual void UpdateKeyboard();      // 0x463720
    virtual bool IsKeyboardPresent();   // 0x463728
    virtual int GetToggles();           // 0x463730
    virtual int GetModifiers();         // 0x463738
    virtual bool ReadKeyboardEvent(EKeyboardEvent *event); // 0x463740
    virtual void SetLayout(int layout); // 0x463748
    virtual bool GetKeyboardState();    // 0x4636B0
    virtual bool HoldKeyboard();        // 0x4636B8  false when it was held already
    virtual bool ReleaseKeyboard();     // 0x4636D8
};

#endif
