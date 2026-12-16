#ifndef GAME_CAS_SIMMODELPART_H
#define GAME_CAS_SIMMODELPART_H

#pragma interface

#include "common/BitFlags.h"
#include "common/types.h"
#include "game/cas/CasSimDescription.h"

class SimModelTSC6;
class SimBodyPart;
class EIStaticModel;
class ERTexture;
class CasEventMorphCharacter;
struct EVec2;

// Wii: SimModelPart, the model of one body part of a Sim being drawn (CAS and in game). One
// subclass per body part; GetType returns the part, 0x1A (head) to 0x28 (unused), the
// Character::eBodyPart values SimBodyPart uses. PS2 vtables: 0x4AC7E8 for this class, and the
// subclasses' at 0x120 steps below it, from 0x4AC6C8 (head) down to 0x4AB708 (unused). The
// overridden slots of each match the Wii's.
class SimModelPart {
public:
    SimModelTSC6 *mModel;          // 0x00  the Sim's model; Init stores it (Wii +0x4)
    BitFlags<u32> mFlags;          // 0x04  Init sets bit 10 (Wii +0x8)
    EIStaticModel *mStaticModel;   // 0x08  Wii +0xc
    SimBodyPart *mBodyPart;        // 0x0c  the description's part; GetExpectedModelID asks it (Wii +0x10)
    // vtable pointer                 0x10  GCC 2.95 puts it after the data; Wii has it at 0

    virtual ~SimModelPart();
    virtual void Init(SimModelTSC6 *model, bool a);
    virtual void Reset();
    virtual int GetType() const = 0;
    virtual u32 GetAltShaderID() const;
    virtual int GetAltBodyPart() const;
    virtual bool VerifyRequiredModels() const;
    virtual bool Update(bool a, bool b, bool c);
    virtual bool ChangeModel(u32 id, bool a, bool b, bool c);
    virtual void DeallocateModel();
    virtual void RebuildModified();
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
    virtual void WeldSharedVertices(Character::eBodyPart part, bool a);
    virtual void ApplySkin();
    virtual void ReapplySkin();
    virtual void TransformModelUV();
    virtual void GetModelUVTransformParameters(EVec2 &a, EVec2 &b, u32 &c, EVec2 &d, EVec2 &e);
    virtual void ApplyLatticeMorphing();
    virtual bool ClothingSetHasMorphTargets() const;
    virtual int GetNumMorphTargetRegions() const;
    virtual int GetMaxNumMorphTargetsInAnyRegion() const;
    virtual int GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion region);
    virtual void GetMorphTargetResID(Sim::eMorphTargetRegion region, u32 *ids, u32 count);
    virtual void LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion region);
    virtual void ApplyMorphTargets(bool a);
    virtual void ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion region, f32 value, bool a);
    virtual void HandleMorphTargetEvent(const CasEventMorphCharacter &event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion region);
    virtual void DeallocateMorphResources();
    virtual void *GetModelPart(Character::eBodyPart part);
    virtual SimModelPart *GetSimModelPart(Character::eBodyPart part);
    virtual ERTexture *GetQuadrantTexture(Sim::eSimPartsMapLocation location);
    virtual void SwapChangingData(EIStaticModel *model, BitFlags<u32> flags);

    u32 GetExpectedModelID() const;
    u32 GetExpectedModelIDInline() const { return mBodyPart->GetModelID(); }
    u32 GetCurrentModelID() const;
    // Wii: a function, inlined on PS2: which of the four skin maps the part is drawn with.
    Sim::eSimPartsMapLocation GetLayoutMapNumber() const
    {
        return (Sim::eSimPartsMapLocation)mBodyPart->GetLayoutMapNumber();
    }
    void SetSimDescription(CasSimDescription &description); // 0x148E18
    // Wii: GetModel and GetModelFlags, inlined on PS2.
    EIStaticModel *GetModel() { return mStaticModel; }
    BitFlags<u32> *GetModelFlagsPtr() { return &mFlags; }
    bool GetModelFlag(int flag) const { return mFlags[flag]; }
    void SetModelFlag(int flag, bool value) { mFlags.setFlag(flag, value); }
};

// The head: it alone has morph targets.
class SimModelPartHead : public SimModelPart {
public:
    virtual ~SimModelPartHead();
    virtual int GetType() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
    virtual bool ClothingSetHasMorphTargets() const;
    virtual int GetNumMorphTargetRegions() const;
    virtual int GetMaxNumMorphTargetsInAnyRegion() const;
    virtual int GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion region);
    virtual void GetMorphTargetResID(Sim::eMorphTargetRegion region, u32 *ids, u32 count);
    virtual void LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion region);
    virtual void ApplyMorphTargets(bool a);
    virtual void ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion region, f32 value, bool a);
    virtual void HandleMorphTargetEvent(const CasEventMorphCharacter &event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion region);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion region);
};

class SimModelPartFacialFeature : public SimModelPart {
public:
    virtual ~SimModelPartFacialFeature();
    virtual int GetType() const;
    virtual u32 GetAltShaderID() const;
};

class SimModelPartHair : public SimModelPart {
public:
    virtual ~SimModelPartHair();
    virtual int GetType() const;
    virtual u32 GetAltShaderID() const;
    virtual int GetAltBodyPart() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartGlasses : public SimModelPart {
public:
    virtual ~SimModelPartGlasses();
    virtual int GetType() const;
};

class SimModelPartTorso : public SimModelPart {
public:
    virtual ~SimModelPartTorso();
    virtual int GetType() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartLowerBody : public SimModelPart {
public:
    virtual ~SimModelPartLowerBody();
    virtual int GetType() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartShoes : public SimModelPart {
public:
    virtual ~SimModelPartShoes();
    virtual int GetType() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartHat : public SimModelPart {
public:
    virtual ~SimModelPartHat();
    virtual int GetType() const;
    virtual u32 GetAltShaderID() const;
    virtual int GetAltBodyPart() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartNecklaceEarring : public SimModelPart {
public:
    virtual ~SimModelPartNecklaceEarring();
    virtual int GetType() const;
};

class SimModelPartArmAccessory : public SimModelPart {
public:
    virtual ~SimModelPartArmAccessory();
    virtual int GetType() const;
};

class SimModelPartBelt : public SimModelPart {
public:
    virtual ~SimModelPartBelt();
    virtual int GetType() const;
};

class SimModelPartAddonUpperBody : public SimModelPart {
public:
    virtual ~SimModelPartAddonUpperBody();
    virtual int GetType() const;
};

class SimModelPartAddonLowerBody : public SimModelPart {
public:
    virtual ~SimModelPartAddonLowerBody();
    virtual int GetType() const;
};

class SimModelPartSleeves : public SimModelPart {
public:
    virtual ~SimModelPartSleeves();
    virtual int GetType() const;
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const;
};

class SimModelPartUnused : public SimModelPart {
public:
    virtual ~SimModelPartUnused();
    virtual int GetType() const;
};

#endif
