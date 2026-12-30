#ifndef GAME_UI_TARGETS_TSC5_KBXTARGET_H
#define GAME_UI_TARGETS_TSC5_KBXTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialogCallback.h"

class Neighbor;

// Wii: KBXTarget, the on-screen keyboard. PS2 vtable 0x4D3260: the destructor (0x2DE790)
// stores it, and HelpDialogCallback's own (0x4D38A8) at 0x88, since KBX overrides nothing
// there; Draw is UIObjectBase's. Names ours.
class KBXTarget : public UIObjectBase, public HelpDialogCallback {
public:
    UIDialog mDialog;       // 0x8c  Wii 0xA8
    u32 mFilter;            // 0x120 a button filter id the destructor pops
    int field_0x124;        // 0x124 Wii a byte
    UIObjectBase *mChild;   // 0x128 a target the destructor deletes
    u16 mText[1];  // 0x12c  Wii +0x154, the typed name; its length is not known yet

    // Wii: m_spNeighbor, the Sim being named.
    static Neighbor *m_spNeighbor; // 0x499D70

    static void SetNeighborToBeNamed(Neighbor *neighbor); // 0x2EB268
    KBXTarget();          // 0x2DE1B8
    virtual ~KBXTarget(); // 0x2DE790
    virtual void SetVariable(const char *name, const char *value); // 0x2EB0C8
    void EndDialog(bool accepted);                         // 0x2EB278
    void DestroyKeyboard();                                // 0x2EB2E8
    void LaunchKeyboard();                                 // 0x2DE930
    void TryQuit_DialogSelectionCallback(int selection);   // 0x2EB2A8
    virtual int GetVariable(const char *name);    // a char *
    virtual int GetLocalizable(const char *name); // a u16 *
    virtual void Update();                        // 0x2EB220
};

#endif
