#ifndef GAME_SIMULATOR_CORE_UIDIALOG_H
#define GAME_SIMULATOR_CORE_UIDIALOG_H

// The vtable stays an external symbol, so the rebuild links to the game's copy at 0x4CE690.
#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/ui/core/CommandTable.h"

class ERShader;

// Wii: UIDialog, a dialog the tree primitives open. The slot order is EdithDialogPrimitive's
// vtable (0x4BBD10), whose last two slots are this class's functions. GCC 2.95 puts the vptr
// after the fields, at 0x90. PS2 offsets are the Wii constructor's less 4 (Wii's vptr is
// first): its five BString2 are at Wii 0x30 to 0x40, and the destructor frees them here at
// 0x2C to 0x3C, last first.
class UIDialog {
public:
    int mNumButtons;        // 0x00  Wii 0x04; the selection -1 means the last button. Name ours.
    int field_0x4;          // 0x04
    int field_0x8;          // 0x08
    int field_0xc;          // 0x0c
    int field_0x10;         // 0x10
    int field_0x14;         // 0x14
    int field_0x18;         // 0x18
    int field_0x1c;         // 0x1c
    int field_0x20;         // 0x20
    int field_0x24;         // 0x24
    bool field_0x28;        // 0x28  Wii a byte
    BString2 field_0x2c;    // 0x2c  Wii 0x30
    BString2 field_0x30;    // 0x30  Wii 0x34
    BString2 field_0x34;    // 0x34  Wii 0x38
    BString2 field_0x38;    // 0x38  Wii 0x3C
    BString2 field_0x3c;    // 0x3c  Wii 0x40
    // Three pictures, each a shader or a shader's id: the icon, its background, and the picture
    // beside the text with its height and width (G2DTarget::SetShaders).
    ERShader *field_0x40;   // 0x40
    u32 field_0x44;         // 0x44
    ERShader *field_0x48;   // 0x48
    u32 field_0x4c;         // 0x4c
    ERShader *field_0x50;   // 0x50
    u32 field_0x54;         // 0x54
    s16 field_0x58;         // 0x58
    s16 field_0x5a;         // 0x5a
    // The Wii's fire code dialog gives each one a callback of its own. Names ours.
    CBFunctor1<int> mSelectionFunctor; // 0x5c  Wii 0x60
    CBFunctor0 mZeroInputFunctor;      // 0x6c  Wii 0x74
    CBFunctor0 mClosedFunctor;         // 0x7c  Wii 0x88
    const char *field_0x8c;            // 0x8c  MemCardSaveLoad sets its bank name

    // Inlined wherever a dialog is made (HelpDialog's constructor, 0x272230).
    // The empty 16-bit string is a literal: under #pragma interface a static const array here is
    // never emitted, so a reference to one would not link.
    UIDialog()
        : mNumButtons(0), field_0x4(0), field_0x8(0), field_0xc(0), field_0x10(0), field_0x14(1),
          field_0x18(-1), field_0x1c(0), field_0x20(0), field_0x24(0), field_0x28(0), field_0x40(0),
          field_0x44(0), field_0x48(0), field_0x4c(0), field_0x50(0), field_0x54(0), field_0x58(0),
          field_0x5a(0), mSelectionFunctor(0), mZeroInputFunctor(0), mClosedFunctor(0)
    {
        field_0x2c = (const u16 *)"\0";
        field_0x34 = (const u16 *)"\0";
        field_0x38 = (const u16 *)"\0";
        field_0x3c = (const u16 *)"\0";
    }
    virtual ~UIDialog();                         // slot 0, 0x2BB530
    virtual void SelectionCallback(int selection); // slot 1, 0x2B8DA0
    virtual void ZeroInputCallback();            // slot 2, 0x2B8DA8
    virtual void DialogClosedCallback();         // slot 3, 0x2B8DB0

    void SpawnDialog(); // 0x2BB5B8, hands the dialog to _globals' G2DTarget
    void HideDialog();  // 0x2BB5E0, empties four of the strings and hides the G2D
};

#endif
