#ifndef GAME_UI_TARGETS_CAS_CASGRIDTARGET_H
#define GAME_UI_TARGETS_CAS_CASGRIDTARGET_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"
#include "game/statemachine/UIObjectBase.h"

class CasSimDescription;
class EResource;

// Wii: CASGridTarget, the Create-a-Sim item grid (its Flash names start "CGR_"). PS2 vtable
// 0x4C7D38, its CasListener vtable 0x4C7CD0; Draw is UIObjectBase's. Wii keeps the CasListener
// at 0xA4, so its fields from there are PS2's plus 0x1C. Names ours.
class CASGridTarget : public UIObjectBase, public CasListener {
public:
    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    int mHighlighted; // 0x90  Wii 0xAC: the grid cell under the cursor, an index into mIndexes
    int field_0x94;   // 0x94
    int mTotalItems; // 0x98  Wii 0xB4: the grid's item count ("CGR_TotInv")
    u32 mFocus;      // 0x9c  Wii 0xB8: the CAS screen's UI focus when the grid opened
    u32 mFilter;     // 0xa0  Wii 0xBC: "Cas_Grid_Filter", which the destructor removes
    // Wii: seventeen shader fields from 0xC0; CreateSelectionShaders takes a reference to
    // each, and the destructor lets the first sixteen go in a loop and the last on its own.
    // Names ours.
    EResource *mSelectionShaders[16]; // 0xa4
    EResource *mLastSelectionShader;  // 0xe4
    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator> mIndexes; // 0xe8  Wii 0x104
    bool mFemale;    // 0xf8  Wii 0x114: "CAS_gender" is 1 (Wii compares it with the female
                     // gender index)

    // Wii: the sixteen cells' names in the Flash screen, "CGR_item00" on.
    static const char *GridGadgetShaderTable[]; // 0x4C7670

    CASGridTarget(CasMediator &mediator);                          // 0x28FCB8
    virtual ~CASGridTarget();                                      // 0x290598
    virtual void SetVariable(const char *name, const char *value); // 0x290918
    virtual int GetVariable(const char *name);                     // 0x295260, a char *
    virtual int GetLocalizable(const char *name);                  // 0x295368, always 0
    virtual void Update();                                         // 0x295370, empty on PS2

    int ConvertCurUIFocusToCharDescriptionField(CasSimDescription *sim); // 0x2911A8
    // Fills the grid from the edited Sim: the tattoo styles of a tattoo focus, otherwise the
    // clothing sets of the focused body part.
    void Initialize(); // 0x2907D8
    void CreateSelectionShaders(); // 0x2912D0  Wii's name
    // Wii: GetHighlightedOption and GetHighlightedClothingItemInstanceID, inlined on PS2
    // (CASTargetTSC6::SetVariable_CGR_Delete): the highlighted cell's set and item, or -1 and 0.
    int GetHighlightedOption() const
    {
        if (mHighlighted >= 0 && mHighlighted < (int)mIndexes.size())
            return mIndexes[mHighlighted].clothingSetIndex;
        return -1;
    }
    u16 GetHighlightedClothingItemInstanceID() const
    {
        if (mHighlighted >= 0 && mHighlighted < (int)mIndexes.size())
            return mIndexes[mHighlighted].itemID;
        return 0;
    }
    // Wii's name (CASTargetTSC6::GetVariable): the set's flag 0 says it can't be deleted.
    bool GetIsHighlightedOptionDeletable() const
    {
        if (mHighlighted >= 0 && mHighlighted < (int)mIndexes.size())
            return !(mIndexes[mHighlighted].flags & 1);
        return false;
    }
    // Each focus's CasEventChangeCharacter change; false when it has none.
    bool ConvertCurUIFocusToChangeEvent(int &change); // 0x2910A0
    Character::eBodyPart GetCurrentUIFocusBodyPart(); // 0x295450
    void SubGetLocalizable(const char *name, u16 *text, int length); // 0x290B28
    // Wii: IsCharacterMale, inlined on PS2 (SubGetLocalizable): flag 0 of the edited Sim.
    inline bool IsCharacterMale(); // CASGridTarget.cpp
    bool ConvertUiFocusToBodyPart(u32 focus, Character::eBodyPart &part);             // 0x295380
    inline bool ConvertUiFocusToBodyPartInline(u32 focus, Character::eBodyPart &part);
    inline bool ConvertUiFocusToBodyTextureTypeInline(u32 focus, Sim::eTattooLocation &location);
    bool ConvertUiFocusToBodyTextureType(u32 focus, Sim::eTattooLocation &location); // 0x295430
};

#endif
