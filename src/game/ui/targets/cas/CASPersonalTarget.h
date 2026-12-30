#ifndef GAME_UI_TARGETS_CAS_CASPERSONALTARGET_H
#define GAME_UI_TARGETS_CAS_CASPERSONALTARGET_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIScreenManager.h"

// Wii: CASPersonalTarget, Create-a-Sim's personality screen. PS2 vtable 0x4C7E88, its
// CasListener vtable 0x4C7E20; Draw is UIObjectBase's. Wii keeps the CasListener at 0xA4, so
// its fields from there are PS2's plus 0x1C.
class CASPersonalTarget : public UIObjectBase, public CasListener {
public:
    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    s8 mSavedPersVals[5]; // 0x90  Wii 0xAC: outgoing, nice, playful, neat, active, from the
                          // names SetVariable stores them under
    bool field_0x98;      // 0x98  the constructor's argument: screen 0x15, not 0x13. Name ours.

    CASPersonalTarget(CasMediator &mediator, bool a);              // 0x28E558
    virtual ~CASPersonalTarget();                                  // 0x28F0E8
    virtual void SetVariable(const char *name, const char *value); // 0x28F270
    virtual int GetVariable(const char *name);                     // 0x28F598, a char *
    virtual int GetLocalizable(const char *name);                  // 0x28F798, a u16 *
    virtual void Update();                                         // 0x294F70

    s8 GetSavedPersVal(s8 trait); // 0x294FF0
    // The personality trait a Flash name stands for: Sloppy 0, Neat 1, Shy 2, Outgoing 3,
    // Lazy 4, Active 5, Serious 6, Playful 7, Grouchy 8, Nice 9; anything else is 5.
    s16 ConvertFromPersonalityTextToEnum(const char *text); // 0x28F460
    // The Sim acts out the trait that was touched.
    void HandlePersonalityAnimation(const char *text); // 0x294F78
    void SetVariableSubnav(UIScreenID screen, int row, int column); // 0x294FE0, empty on PS2
    // Wii's names, from GetLocalizable.
    void ParseSignText(s16 sign, u16 *text);                 // 0x28F9A8  the star sign's name
    void ParsePersonalityText(const char *name, u16 *text);  // 0x28FAE8  a trait's description
    void ParseDescriptionText(s16 index, u16 *text);         // 0x294FB8  empty text on PS2
    void GetLocalizableSubnav(UIScreenID screen, int row, u16 *text); // 0x294FE8, empty on PS2
};

#endif
