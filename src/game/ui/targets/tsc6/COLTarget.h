#ifndef GAME_UI_TARGETS_TSC6_COLTARGET_H
#define GAME_UI_TARGETS_TSC6_COLTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"

// Wii: COLTarget, the collection screen: the tribe's hieroglyph and treasure map pieces.
class COLTarget : public UIObjectBase {
public:
    UIStringGenerator mShaderNames; // 0x88  Wii 0xA4: "COL_shdr0" to "COL_shdr8". Name ours.
    int mTab;                       // 0x90  Wii 0xAC: 0 the hieroglyphs, 1 the treasure map. Name ours.
    u32 mFilter;                    // 0x94  Wii 0xB0, a button filter id. Name ours.

    static u32 m_heiroglyphics_shaders[9]; // 0x499D80, Wii's names, its spelling included
    static u32 m_treasure_map_shaders[9];  // 0x499DA8

    COLTarget();                                                   // 0x2EC128
    virtual ~COLTarget();                                          // 0x2EC838
    virtual void SetVariable(const char *name, const char *value); // 0x2F9888
    virtual int GetVariable(const char *name);                     // 0x2EC9A8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2ECAD8, a u16 *
    virtual void Update();                                         // 0x2F9920

    void ChangeTab(int tab, bool installPieces); // 0x2ECC90, Wii's name
    int GetNumberOfPiecesThisTab();              // 0x2F9928, Wii's name
    char *GetCountsString();                     // 0x2ECE58, Wii's name
};

#endif
