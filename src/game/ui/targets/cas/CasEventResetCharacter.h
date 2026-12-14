#ifndef GAME_UI_TARGETS_CAS_CASEVENTRESETCHARACTER_H
#define GAME_UI_TARGETS_CAS_CASEVENTRESETCHARACTER_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

// Wii: CasEventResetCharacter, a Create-a-Sim undo event. PS2 vtable 0x4C7EE8 (the copy beside
// CasEventResetCharacter's; the game has a second one from game/cas), slots: destructor, Log.
class CasEventResetCharacter : public CasEvent {
public:
    virtual ~CasEventResetCharacter(); // 0x292998
    virtual void Log() const; // 0x2929C0, empty on PS2
};

#endif
