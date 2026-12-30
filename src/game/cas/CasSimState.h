#ifndef GAME_CAS_CASSIMSTATE_H
#define GAME_CAS_CASSIMSTATE_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"

// Wii: CasSimState, one family slot's Sim in Create-a-Sim: the one being edited and the one to go
// back to. PS2 vtable 0x4ACB70. The getter the UI targets call is out of line on PS2 too.
class CasSimState : public CasListener {
public:
    CasSimDescription *mSimDescription;    // 0x08
    CasSimDescription *mStoredDescription; // 0x0c  StoreCharacter copies the first one here
    int mId;                               // 0x10  the slot; InitCharacter events carry one

    CasSimState();                                          // 0x1451D8
    CasSimState(const CasSimDescription &description, int id); // 0x145248
    virtual ~CasSimState();                                 // 0x1452C8
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter &event); // 0x131350
    virtual void HandleEventInitCharacter(const CasEventInitCharacter &event);     // 0x145368
    virtual void HandleEventResetCharacter(const CasEventResetCharacter &event);   // 0x131090
    virtual void HandleEventStoreCharacter(const CasEventStoreCharacter &event);   // 0x1453D8
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter &event);   // 0x131458

    CasSimDescription *GetSimDescription(); // 0x145410
};

#endif
