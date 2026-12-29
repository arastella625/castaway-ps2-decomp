#ifndef GAME_CAS_SIMMODELTSC6_H
#define GAME_CAS_SIMMODELTSC6_H

#pragma interface

#include "common/types.h"
#include "engine/graphics/ETextureDef.h"
#include "game/cas/SimModelPart.h"
#include "game/cas/CasSimDescription.h"

class SimModelPart;
class ERTexture;
class EIStaticModel;
class CasMediator;
class ERModel;
class CasEventMorphCharacter;
class CasMediator;

// Wii: SimTexturePart, one of the four composited skin maps of a Sim model (0x20 bytes: the
// stride CompositeSkinPart indexes by). Only what's called is declared.
class ETextureDef;
class SimTexturePart {
public:
    SimModelTSC6 *mModel;  // 0x00  Wii +0x4 (the Wii's vptr is first)
    ERTexture *mTexture;   // 0x04  Wii +0x8; Deallocate hands it back to _textureman
    EString mName;         // 0x08  Wii +0xc; set by Init
    EString field_0xc;     // 0x0c
    EString field_0x10;    // 0x10
    u8 mLocation;          // 0x14  Wii +0x18; a Sim::eSimPartsMapLocation
    u8 pad_0x15[3];        // 0x15
    bool mHighRes;         // 0x18  Wii: IsHighRes; Create's second argument
    // vtable pointer         0x1c  (0x4AB6E8: the destructor and Init)

    SimTexturePart(); // 0x149830
    virtual ~SimTexturePart();
    virtual void Init(SimModelTSC6 *model, Sim::eSimPartsMapLocation location, const char *name);

    void Composite(); // 0x13F458
    static void GetSkinTextureDef(ETextureDef &def, bool highRes); // 0x149950
    static inline void GetSkinTextureDefInline(ETextureDef &def, bool highRes);
    void Create(const char *name, bool highRes); // 0x13F060
    void Deallocate();
    ERTexture *GetTexture() const { return mTexture; }
    // Wii's names, inlined on PS2.
    bool IsHighRes() const { return mHighRes; }
    const char *GetBaseName() const { return field_0xc.c_str(); }
    ERTexture *SwapChangingData(ERTexture *texture);
};

// Wii: SimModelTSC6, the model of a whole Sim: one SimModelPart per body part and four skin
// maps. PS2 vtable 0x4AB5B8 (the destructor, 0x131F98, stores it at 0x1FC). The virtual
// functions are in the Wii's vtable order.
class SimModelTSC6 {
public:
    u32 field_0x0;                    // 0x000  0 from the constructor
    CasSimDescription *mSimDescription; // 0x004  Wii +0x8
    SimModelPart *mParts[15];         // 0x008  by body part, 0x1A first
    SimTexturePart mSkinParts[4];     // 0x044
    // The parts themselves, 0x14 bytes each; mParts points at them. Their order is the Wii
    // constructor's. Names ours.
    SimModelPartHead mHead;                       // 0x0c4
    SimModelPartFacialFeature mFacialFeature;     // 0x0d8
    SimModelPartHair mHair;                       // 0x0ec
    SimModelPartGlasses mGlasses;                 // 0x100
    SimModelPartTorso mTorso;                     // 0x114
    SimModelPartLowerBody mLowerBody;             // 0x128
    SimModelPartShoes mShoes;                     // 0x13c
    SimModelPartHat mHat;                         // 0x150
    SimModelPartNecklaceEarring mNecklaceEarring; // 0x164
    SimModelPartArmAccessory mArmAccessory;       // 0x178
    SimModelPartBelt mBelt;                       // 0x18c
    SimModelPartAddonUpperBody mAddonUpperBody;   // 0x1a0
    SimModelPartAddonLowerBody mAddonLowerBody;   // 0x1b4
    SimModelPartSleeves mSleeves;                 // 0x1c8
    SimModelPartUnused mUnused;                   // 0x1dc
    // The parts being changed to, one slot per body part, or null (Wii: GetChangingSimModelPart).
    SimModelPart **mChangingParts;    // 0x1f0
    // The four maps being changed to, or null (Wii: GetChangingQuadrantTexture).
    SimTexturePart *mChangingSkinParts; // 0x1f4
    bool mHighResolution;             // 0x1f8  Wii: a byte at 0x1ec
    // vtable pointer                    0x1fc  GCC 2.95 puts it after the data

    // Wii: the body parts in drawing order, 14 of them (0x4AA498).
    static Character::eBodyPart s_simBodyPartRenderOrder[14];

    SimModelTSC6(); // 0x131AB8
    // Wii: a function, inlined on PS2 (SimImageMaker).
    static int ConvertSpeciesToGenderIndex(Character::eSpecies species)
    {
        switch ((int)species) {
        case 0:
            return 1;
        case 1:
            return 0;
        }
        return 0;
    }
    void GetImageModels(Sim::eImageModelSetType type, Character::eBodyPart *parts, u32 max,
                        u32 &count); // 0x133048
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
    virtual EIStaticModel *GetModelPart(Character::eBodyPart part); // the part's model
    virtual Character::eBodyPart GetBodyPartStart();
    virtual Character::eBodyPart GetBodyPartEnd();
    virtual int GetNumBodyParts();
    virtual int GetNumRenderableBodyParts();
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter &event, CasMediator *mediator);
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter &event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetAllModels();
    virtual bool GetChangedModels(int *changed);
    virtual bool VerifyRequiredModels();
    virtual void ApplyAllLatticeMorphs();
    virtual void ApplyAllMorphTargets(bool a);
    virtual void LoadCurrentBrowseMorphTargets(Character::eBodyPart part, Sim::eMorphTargetRegion region);
    virtual void UpdateReweld(bool a);
    virtual void CompositeSkinPart(u8 index);
    virtual void SetHighResolution(bool high);
    virtual bool BodyPartContainsMorphTargets(Character::eBodyPart part);
    virtual BitFlags<u32> *GetModelFlags(Character::eBodyPart part);
    virtual bool GetModelFlag(Character::eBodyPart part, int flag);
    virtual void SetModelFlag(Character::eBodyPart part, int flag, bool value);

    CasSimDescription *GetSimDescription();
    SimModelPart *GetSimModelPart(Character::eBodyPart part); // 0x145908
    // Wii: SetSimModelPart, GetSimModelPart and the two for the parts being changed to. PS2
    // inlines them in SimModelPart's functions; the bodies are in SimModelTSC6Inline.h.
    inline void SetSimModelPart(Character::eBodyPart part, SimModelPart *model);
    inline SimModelPart *GetSimModelPartInline(Character::eBodyPart part);
    inline SimModelPart *GetChangingSimModelPart(Character::eBodyPart part);
    inline EIStaticModel *GetChangingModelPart(Character::eBodyPart part);
    void DeallocateAllSkinTextures();
    void WeldChangedBodyParts() { WeldChangedBodyParts(mParts); } // Wii's name, inlined on PS2
    void WeldChangedBodyParts(SimModelPart **parts); // 0x132B90, Wii's name
    bool PrepareChangingModels();   // 0x132680
    void UseChangingModels();       // 0x1324B0
    void DeallocateChangingData();  // 0x1321F8  Wii's name
    bool AllMorphDataDeallocated(); // 0x132F28
    // Fill parts with what a portrait or the head's picture shows, up to max, and count them.
    void GetPortraitModels(Character::eBodyPart *parts, u32 max, u32 &count); // 0x145E48
    void GetSimHeadModels(Character::eBodyPart *parts, u32 max, u32 &count);  // 0x145F20
    Sim::eMorphTargetRegion GetMorphRegionStart(Character::eBodyPart part);   // 0x146378
    static inline Sim::eMorphTargetRegion GetMorphRegionStartInline(Character::eBodyPart part);
    void UnregisterUserSelectedMorphTargetsInRegion(Character::eBodyPart part,
                                                    Sim::eMorphTargetRegion region); // 0x1463C8
    void PromoteCurrentBrowseMorphTargets(Character::eBodyPart part,
                                          Sim::eMorphTargetRegion region); // 0x1464C0
    void CopyWeightsFromUserSelectedToCurrentBrowse(Character::eBodyPart part,
                                                    Sim::eMorphTargetRegion region); // 0x1465C0
    // The four as SimModelPartHead has them inlined; SimModelPartHeadMorph.cpp has the bodies.
    inline void UnregisterUserSelectedInline(Character::eBodyPart part, Sim::eMorphTargetRegion region);
    inline void PromoteCurrentBrowseInline(Character::eBodyPart part, Sim::eMorphTargetRegion region);
    inline void CopyWeightsInline(Character::eBodyPart part, Sim::eMorphTargetRegion region);
    // Wii: a function, inlined on PS2.
    inline void UnregisterCurrentBrowseMorphTargets(Character::eBodyPart part);
    // Wii: functions, inlined on PS2 (SimModelPart::GetQuadrantTexture).
    ERTexture *GetChangingQuadrantTexture(Sim::eSimPartsMapLocation location) const
    {
        if (!mChangingSkinParts)
            return 0;
        return mChangingSkinParts[location].GetTexture();
    }
    ERTexture *GetQuadrantTexture(Sim::eSimPartsMapLocation location) const
    {
        return mSkinParts[location].GetTexture();
    }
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

// The skin maps' sizes in units of 128 pixels, in play and in Create-a-Sim.
extern u16 gSimPartsMapSizeMultiplier_Game;
extern u16 gSimPartsMapSizeMultiplier_CAS;

// What a skin map is made with: 8 bits a pixel and a palette of 256 32-bit colours.
inline void SimTexturePart::GetSkinTextureDefInline(ETextureDef &def, bool highRes)
{
    def.mWidth = (highRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) << 7;
    def.mHeight = (highRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) << 7;
    def.mBitsPerPixel = 8;
    def.field_0x14 = 0x100;
    def.field_0x18 = 0;
    def.mFlags |= 0x800;
    def.field_0x19 = 2;
    def.field_0x1b = 0x20;
}

#endif
