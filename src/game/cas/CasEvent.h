#ifndef GAME_CAS_CASEVENT_H
#define GAME_CAS_CASEVENT_H

#pragma interface

#include "common/types.h"

// Wii: CasEvent, an event of Create-a-Sim's undo history. Abstract: both slots of its vtable
// (0x4AF3A0) are __pure_virtual (0x357458), so the destructor is pure too. One word, then the
// vptr at +4. The out-of-line destructor is 0x141A48; the subclasses compiled beside its body
// inline it (CasEventStoreCharacter, CasEventSetMorphRegion define it inline in their .cpp),
// CasEventResetCharacter calls it.
class CasEvent {
public:
    int field_0x0; // 0x00  the category; CasListener::HandleEvent switches on it

    // Wii: GetCategory, inlined on PS2 (CasListener::HandleEvent).
    int GetCategory() const { return field_0x0; }

    CasEvent() {}
    CasEvent(int category) : field_0x0(category) {}
    virtual ~CasEvent() = 0;
    virtual void Log() const = 0;
};

#endif
