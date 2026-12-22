#ifndef GAME_UI_TARGETS_CAS_CASEVENTSTORECHARACTER_H
#define GAME_UI_TARGETS_CAS_CASEVENTSTORECHARACTER_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

// Wii: CasEventStoreCharacter, the edited Sim is kept. Category 3, which CasListener::HandleEvent sends
// to the handler of the same name; CASTargetTSC6 posts it with PS2 vtable 0x4C7C70.
// Slots: destructor, Log.
class CasEventStoreCharacter : public CasEvent {
public:
    CasEventStoreCharacter() { SetCategory(CATEGORY_STORE_CHARACTER); }
    virtual ~CasEventStoreCharacter(); // 0x2937E0
    virtual void Log() const; // 0x293808, empty on PS2
};

#endif
