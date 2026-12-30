#ifndef GAME_SIMULATOR_CORE_EDITHDIALOGPRIMITIVE_H
#define GAME_SIMULATOR_CORE_EDITHDIALOGPRIMITIVE_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4BBD10.
#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"

// Wii: EdithDialogPrimitive, the dialog the tree's dialog primitive shows. vtable 0x4BBD10.
class EdithDialogPrimitive : public UIDialog {
public:
    // Wii's names.
    int DoPlanThoughtBalloon(int plan, int time);   // 0x1EE898
    inline void ResetDialogParameters();            // EdithDialogThoughtBalloon.cpp
    bool SetDialog(class StackElem *elem, const struct DialogParam *param, class cXObject *object,
                   bool modal);                     // 0x1EDBC8

    int mSelection; // 0x94  the button chosen. Name ours.

    int GetModalDialogResult() const { return mSelection; } // Wii too

    EdithDialogPrimitive(); // 0x1ED938
    virtual ~EdithDialogPrimitive();                // 0x248F50
    virtual void SelectionCallback(int selection);  // 0x248F78
};

#endif
