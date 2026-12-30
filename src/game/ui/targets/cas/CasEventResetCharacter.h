#ifndef GAME_UI_TARGETS_CAS_CASEVENTRESETCHARACTER_H
#define GAME_UI_TARGETS_CAS_CASEVENTRESETCHARACTER_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"
#include "game/cas/CasSimDescription.h"

// Wii: CasEventResetCharacter, the edited Sim goes back to the stored one. Category 1, which CasListener::HandleEvent sends
// to the handler of the same name; CASTargetTSC6 posts it with PS2 vtable 0x4C7C90.
// Slots: destructor, Log.
class CasEventResetCharacter : public CasEvent {
public:
    Character::eSpecies mSpecies; // 0x08  Wii: GetSpecies

    CasEventResetCharacter(Character::eSpecies species)
    {
        SetCategory(CATEGORY_RESET_CHARACTER);
        mSpecies = species;
    }
    virtual ~CasEventResetCharacter(); // 0x2937B0
    virtual void Log() const; // 0x2937D8, empty on PS2
    Character::eSpecies GetSpecies() const { return mSpecies; }
};

#endif
