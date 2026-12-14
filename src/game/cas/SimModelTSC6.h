#ifndef GAME_CAS_SIMMODELTSC6_H
#define GAME_CAS_SIMMODELTSC6_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasSimDescription.h"

class SimModelPart;
class CasMediator;
class CasEventMorphCharacter;

// Wii: SimTexturePart, one of the four composited skin maps of a Sim model (0x20 bytes: the
// stride CompositeSkinPart indexes by). Only what's called is declared.
class SimTexturePart {
public:
    u8 pad_0x0[0x20];

    void Composite(); // 0x13F458
};

// Wii: SimModelTSC6, the model of a whole Sim: one SimModelPart per body part and four skin
// maps. PS2 vtable 0x4AB5B8 (the destructor, 0x131F98, stores it at 0x1FC). The virtual
// functions are in the Wii's vtable order.
class SimModelTSC6 {
public:
    u32 pad_0x0;                      // 0x000
    CasSimDescription *mSimDescription; // 0x004  Wii +0x8
    SimModelPart *mParts[15];         // 0x008  by body part, 0x1A first
    SimTexturePart mSkinParts[4];     // 0x044
    u8 pad_0xc4[0x134];               // 0x0c4
    int mHighResolution;              // 0x1f8  Wii: a byte at 0x1ec
    // vtable pointer                    0x1fc  GCC 2.95 puts it after the data

    // Wii: the body parts in drawing order, 14 of them (0x4AA498).
    static Character::eBodyPart s_simBodyPartRenderOrder[14];

    virtual ~SimModelTSC6();
    virtual void Init(CasSimDescription *description, bool a);
    virtual void Reset();
    virtual void SetSimDescription(CasSimDescription *description);
    virtual void ChangeClothing(bool a, bool b);
    virtual void DeallocateAllModels();
    virtual int IsHighResolution();
    virtual Character::eBodyPart GetBodyPartInRenderOrder(u32 index);
    virtual bool BodyPartCanBeMorphedByMorphTargets(Character::eBodyPart part);
    virtual Character::eBodyPart GetAlwaysPresentBodyPart() const;
    virtual void DeallocateMorphResources();
    virtual void CreateSkin(const char *name);
    virtual void ApplySkinToModels();
    virtual void CompositeAllSkin();
    virtual SimModelPart *GetModelPart(Character::eBodyPart part);
    virtual Character::eBodyPart GetBodyPartStart();
    virtual Character::eBodyPart GetBodyPartEnd();
    virtual int GetNumBodyParts();
    virtual int GetNumRenderableBodyParts();
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter &event, CasMediator *mediator);
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter &event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetAllModels();
    virtual void GetChangedModels(int *changed);
    virtual bool VerifyRequiredModels();
    virtual void ApplyAllLatticeMorphs();
    virtual void ApplyAllMorphTargets(bool a);
    virtual void LoadCurrentBrowseMorphTargets(Character::eBodyPart part, Sim::eMorphTargetRegion region);
    virtual void UpdateReweld(bool a);
    virtual void CompositeSkinPart(u8 index);
    virtual void SetHighResolution(bool high);
    virtual bool BodyPartContainsMorphTargets(Character::eBodyPart part);
    virtual u32 GetModelFlags(Character::eBodyPart part);
    virtual bool GetModelFlag(Character::eBodyPart part, int flag);
    virtual void SetModelFlag(Character::eBodyPart part, int flag, bool value);

    CasSimDescription *GetSimDescription();
    // Wii: a function, inlined on PS2: the description, made on first use.
    CasSimDescription &GetSimDescriptionRef()
    {
        if (!mSimDescription)
            mSimDescription = new CasSimDescription(false);
        return *mSimDescription;
    }
    // The overloads the virtual ones pass the part array to.
    void UpdateReweld(bool a, SimModelPart **parts);              // 0x132D78
    bool VerifyRequiredModels(SimModelPart **parts);              // 0x145D50
    void ApplyAllLatticeMorphs(SimModelPart **parts);             // 0x133248
    void DeallocateMorphResources(SimModelPart **parts);          // 0x1460A8
    void ApplyAllMorphTargets(bool a, SimModelPart **parts);      // 0x146240
    void CompositeAllSkin(SimTexturePart *parts);                 // 0x133380
};

#endif
