#ifndef GAME_UI_TARGETS_CAS_CASARCHETYPETARGET_H
#define GAME_UI_TARGETS_CAS_CASARCHETYPETARGET_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"

// Wii: CASArchetypeTarget, the Create-a-Sim archetype grid (its Flash names start "CHT_").
// PS2 vtable 0x4C7DE0, its CasListener vtable 0x4C7D78; Draw is UIObjectBase's. Wii keeps the
// CasListener at 0xA4, so its fields from there are PS2's plus 0x1C; PS2 has no
// WiiMoteToGridInteractor. Names ours.
class CASArchetypeTarget : public UIObjectBase, public CasListener {
public:
    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    int mArchetype; // 0x90  Wii 0xAC: the edited Sim's archetype, as "CHT_InitCell" reports it
    UIStringGenerator mTypeIcons; // 0x94  the seven icons' names, "CHT_TypeIcon0" on
    u32 mFilter;                  // 0x9c  the controller filter the constructor adds
    CasSimDescription mSimDescription; // 0xa0  Wii: GetStoredSimDescription. To 0x3d4, the
                                       //       size CASTargetTSC6::OverlayArchetypeScreen allocates

    CASArchetypeTarget(CasMediator &mediator); // 0x2914E0 (OverlayArchetypeScreen)
    virtual ~CASArchetypeTarget();                                 // 0x291C18
    virtual void SetVariable(const char *name, const char *value); // 0x295750
    virtual int GetVariable(const char *name);                     // 0x2957D8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x291F70, a u16 *
    virtual void Update();                                         // 0x295888

    // Wii's names, inlined on PS2.
    CasSimDescription &GetStoredSimDescription() { return mSimDescription; }
    Sim::eArchetype GetSelectedArchetype() const { return (Sim::eArchetype)mArchetype; }
    // Wii: IsCharacterMale, inlined on PS2.
    inline bool IsCharacterMale() const;
    // The archetype's name and description, written into text.
    void ParseDescriptionText(Sim::eArchetype archetype, u16 *text); // 0x2920A0
    void ParseNameText(Sim::eArchetype archetype, u16 *text);        // 0x292188
};

#endif
