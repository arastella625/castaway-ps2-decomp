#ifndef GAME_UI_TARGETS_CAS_CASEVENTSTORECHARACTER_H
#define GAME_UI_TARGETS_CAS_CASEVENTSTORECHARACTER_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

// Wii: CasEventStoreCharacter, a Create-a-Sim undo event. PS2 vtable 0x4C7EC8 (the copy beside
// CasEventResetCharacter's; the game has a second one from game/cas), slots: destructor, Log.
class CasEventStoreCharacter : public CasEvent {
public:
    virtual ~CasEventStoreCharacter(); // 0x142F68
    virtual void Log() const; // 0x142F98, empty on PS2
};

#endif
