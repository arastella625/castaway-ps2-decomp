#ifndef GAME_UI_TARGETS_TSC6_COLTARGET_H
#define GAME_UI_TARGETS_TSC6_COLTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: COLTarget, the collection screen: the tribe's hieroglyph and treasure map pieces.
class COLTarget : public UIObjectBase {
public:
    u32 pad_0x88[2];
    int mTab; // 0x90  Wii +0xAC: 0 the hieroglyphs, 1 the treasure map. Name ours.

    COLTarget(); // 0x2EC128

    // Nine for either tab. Wii's name and switch; inlined on PS2.
    int GetNumberOfPiecesThisTab()
    {
        if (mTab == 0)
            return 9;
        else
            return 9;
    }
    char *GetCountsString(); // 0x2ECE58, Wii's name
};

#endif
