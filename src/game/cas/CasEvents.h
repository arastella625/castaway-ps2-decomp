#ifndef GAME_CAS_CASEVENTS_H
#define GAME_CAS_CASEVENTS_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

class CasSimDescription;

// The Create-a-Sim events that carry something. Field names are the Wii getters'
// (GetNewFocus, GetRenderCharacter and so on), which PS2 inlines. Each one's destructor has the
// same code, so the class behind an address comes from the category posted with its vtable:
// ChangeFocus 0x4C7EE8 (2), InitCharacter 0x4AC988 (0), ResetCharacterDraw 0x4AB440 (6).

// Wii: CasEventChangeFocus, the screen moved to another part of the Sim.
class CasEventChangeFocus : public CasEvent {
public:
    int mNewFocus;   // 0x08  Wii: CasEventChangeFocus::FocusArea
    int mUIFocus;    // 0x0c  the screen's own number for it. Names from here on ours
    int field_0x10;  // 0x10
    int field_0x14;  // 0x14

    CasEventChangeFocus(int newFocus, int uiFocus, int a, int b)
    {
        SetCategory(CATEGORY_CHANGE_FOCUS);
        mNewFocus = newFocus;
        mUIFocus = uiFocus;
        field_0x10 = a;
        field_0x14 = b;
    }
    virtual ~CasEventChangeFocus(); // 0x292998
    virtual void Log() const;       // 0x2929C0, empty on PS2
    int GetNewFocus() const { return mNewFocus; }
    int GetCurUIFocus() const { return mUIFocus; } // Wii's name
};

// Wii: CasEventInitCharacter, one slot's Sim starts from a description.
class CasEventInitCharacter : public CasEvent {
public:
    CasSimDescription *mSimDescription; // 0x08
    int mRenderCharacter;               // 0x0c
    int mId;                            // 0x10  the slot
    int mBlockOnLoad;                   // 0x14

    inline CasEventInitCharacter(CasSimDescription &description, bool render, int id, bool block);
    virtual ~CasEventInitCharacter(); // 0x142F68
    virtual void Log() const;         // 0x142F98, empty on PS2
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

    // Wii's argument order (CAFTarget::HandleCAS).
    CasEventResetCharacterDraw(bool speciesChanged, bool render, int charID, bool blockOnLoad)
    {
        SetCategory(CATEGORY_RESET_CHARACTER_DRAW);
        mSpeciesChanged = speciesChanged;
        mRenderCharacter = render;
        mCharID = charID;
        mBlockOnLoad = blockOnLoad;
    }
    virtual ~CasEventResetCharacterDraw(); // 0x144AA0
    virtual void Log() const;              // 0x144AD0, empty on PS2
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

    CasEventMorphCharacter(eMorphRegion region, f32 value)
    {
        SetCategory(CATEGORY_MORPH_CHARACTER);
        mMorphRegion = region;
        mMorphValue = value;
    }
    virtual ~CasEventMorphCharacter();
    virtual void Log() const;
    eMorphRegion GetMorphRegion() const { return mMorphRegion; }
    f32 GetMorphValue() const { return mMorphValue; }
};

#endif
