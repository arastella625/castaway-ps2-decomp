#ifndef GAME_CAS_CASEVENT_H
#define GAME_CAS_CASEVENT_H

#pragma interface

#include "common/types.h"

// Wii: CasEvent, an event of Create-a-Sim's undo history. Abstract: both slots of its vtable
// (0x4AF3A0) are __pure_virtual (0x357458), so the destructor is pure too. One word, then the
// vptr at +4. The out-of-line destructor is 0x141A48; the subclasses compiled beside its body
// inline it (CasEventInitCharacter.cpp defines it inline for that), the others call it.
class CasEvent {
public:
    // Wii: CasEvent::EventCategory. Named after the handler CasListener::HandleEvent calls for it.
    enum EventCategory {
        CATEGORY_INIT_CHARACTER = 0,
        CATEGORY_RESET_CHARACTER = 1,
        CATEGORY_CHANGE_FOCUS = 2,
        CATEGORY_STORE_CHARACTER = 3,
        CATEGORY_CHANGE_CHARACTER = 4,
        CATEGORY_MORPH_CHARACTER = 5,
        CATEGORY_RESET_CHARACTER_DRAW = 6,
        CATEGORY_SET_MORPH_REGION = 7
    };

    int field_0x0; // 0x00  the category; CasListener::HandleEvent switches on it

    // Wii: GetCategory, inlined on PS2 (CasListener::HandleEvent).
    int GetCategory() const { return field_0x0; }

    // Wii: every subclass's constructor calls this first in its body, then stores its own
    // fields; the base constructor takes nothing.
    void SetCategory(EventCategory category) { field_0x0 = category; }

    CasEvent() {}
    virtual ~CasEvent() = 0;
    virtual void Log() const = 0;
};

#endif
