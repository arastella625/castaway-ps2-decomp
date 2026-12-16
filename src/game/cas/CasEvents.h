#ifndef GAME_CAS_CASEVENTS_H
#define GAME_CAS_CASEVENTS_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

class CasSimDescription;

// The Create-a-Sim events that carry something. Field names are the Wii getters'
// (GetNewFocus, GetRenderCharacter and so on), which PS2 inlines.

// Wii: CasEventChangeFocus, the screen moved to another part of the Sim.
class CasEventChangeFocus : public CasEvent {
public:
    int mNewFocus; // 0x08

    virtual ~CasEventChangeFocus();
    virtual void Log() const;
    int GetNewFocus() const { return mNewFocus; }
};

// Wii: CasEventInitCharacter, one slot's Sim starts from a description.
class CasEventInitCharacter : public CasEvent {
public:
    CasSimDescription *mSimDescription; // 0x08
    int mRenderCharacter;               // 0x0c
    int mId;                            // 0x10  the slot
    int mBlockOnLoad;                   // 0x14

    virtual ~CasEventInitCharacter();
    virtual void Log() const;
    CasSimDescription *GetSimDescription() const { return mSimDescription; }
    int GetRenderCharacter() const { return mRenderCharacter; }
    int getId() const { return mId; }
    int GetBlockOnLoad() const { return mBlockOnLoad; }
};

// Wii: CasEventResetCharacterDraw, build the Sim's model again.
class CasEventResetCharacterDraw : public CasEvent {
public:
    int mSpeciesChanged;  // 0x08
    int mRenderCharacter; // 0x0c
    int mBlockOnLoad;     // 0x10
    int mCharID;          // 0x14

    virtual ~CasEventResetCharacterDraw();
    virtual void Log() const;
    int DidSpeciesChange() const { return mSpeciesChanged; }
    int GetRenderCharacter() const { return mRenderCharacter; }
    int GetBlockOnLoad() const { return mBlockOnLoad; }
    int GetCharID() const { return mCharID; }
};

// Wii: CasEventMorphCharacter, a slider moved. Regions 0 to 3 are the body's lattices, 4 to 7
// the face's morph targets.
class CasEventMorphCharacter : public CasEvent {
public:
    enum eMorphRegion {
        MORPH_REGION_0,
        MORPH_REGION_1,
        MORPH_REGION_2,
        MORPH_REGION_3,
        MORPH_REGION_4,
        MORPH_REGION_5,
        MORPH_REGION_6,
        MORPH_REGION_7,
        MORPH_REGION_COUNT
    };

    eMorphRegion mMorphRegion; // 0x08
    f32 mMorphValue;           // 0x0c

    virtual ~CasEventMorphCharacter();
    virtual void Log() const;
    eMorphRegion GetMorphRegion() const { return mMorphRegion; }
    f32 GetMorphValue() const { return mMorphValue; }
};

#endif
