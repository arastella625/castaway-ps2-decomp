#ifndef GAME_UI_TARGETS_CAS_CASGRIDTARGET_H
#define GAME_UI_TARGETS_CAS_CASGRIDTARGET_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"

class CasSimDescription;

// Wii: CASGridTarget, the Create-a-Sim item grid (its Flash names start "CGR_"). PS2 vtable
// 0x4C7D38, its CasListener vtable 0x4C7CD0; Draw is UIObjectBase's. Wii keeps the CasListener
// at 0xA4, so its fields from there are PS2's plus 0x1C. Names ours.
class CASGridTarget : public UIObjectBase, public CasListener {
public:
    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    u8 pad_0x90[0x8];
    int mTotalItems; // 0x98  Wii 0xB4: the grid's item count ("CGR_TotInv")

    virtual ~CASGridTarget();                                      // 0x290598
    virtual void SetVariable(const char *name, const char *value); // 0x290918
    virtual int GetVariable(const char *name);                     // 0x295260, a char *
    virtual int GetLocalizable(const char *name);                  // 0x295368, always 0
    virtual void Update();                                         // 0x295370, empty on PS2

    int ConvertCurUIFocusToCharDescriptionField(CasSimDescription *sim); // 0x2911A8
};

#endif
