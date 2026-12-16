#ifndef GAME_UI_TARGETS_CAS_CASEVENTSETMORPHREGION_H
#define GAME_UI_TARGETS_CAS_CASEVENTSETMORPHREGION_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

// Wii: CasEventSetMorphRegion, a Create-a-Sim undo event. PS2 vtable 0x4C7F08 (the copy beside
// CasEventResetCharacter's; the game has a second one from game/cas), slots: destructor, Log.
class CasEventSetMorphRegion : public CasEvent {
public:
    int mMorphRegion; // 0x08  4 to 8; Wii: GetMorphRegion

    int GetMorphRegion() const { return mMorphRegion; }
    virtual ~CasEventSetMorphRegion(); // 0x144AA0
    virtual void Log() const; // 0x144AD0, empty on PS2
};

#endif
