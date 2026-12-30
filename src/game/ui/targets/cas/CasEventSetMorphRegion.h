#ifndef GAME_UI_TARGETS_CAS_CASEVENTSETMORPHREGION_H
#define GAME_UI_TARGETS_CAS_CASEVENTSETMORPHREGION_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

// Wii: CasEventSetMorphRegion, which part of the face the sliders move. Category 7, which CasListener::HandleEvent sends
// to the handler of the same name; CASTargetTSC6 posts it with PS2 vtable 0x4C7CB0.
// Slots: destructor, Log.
class CasEventSetMorphRegion : public CasEvent {
public:
    int mMorphRegion; // 0x08  4 to 8; Wii: GetMorphRegion

    int GetMorphRegion() const { return mMorphRegion; }
    CasEventSetMorphRegion(int region)
    {
        SetCategory(CATEGORY_SET_MORPH_REGION);
        mMorphRegion = region;
    }
    virtual ~CasEventSetMorphRegion(); // 0x293780
    virtual void Log() const; // 0x2937A8, empty on PS2
};

#endif
