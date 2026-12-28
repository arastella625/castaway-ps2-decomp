// SimModelTSC6's loops over a set of parts: the ones in use, or the ones being changed to.

#include "game/cas/SimModelTSC6.h"

#include "common/ERQuickdata.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/ERModel.h"
#include "game/cas/MorphUtilities.h"
#include "game/cas/SimModelPart.h"
#include "game/level/EIStaticModel.h"

// Swaps in what PrepareChangingModels made. A part that had nothing new is freed.
void SimModelTSC6::UseChangingModels()
{
    if (!mChangingParts || !mChangingSkinParts)
        return;
    int swapped[15];
    for (u8 i = 0; i < 15; i++) {
        swapped[i] = 0;
        if (mChangingParts[i]) {
            EIStaticModel *model = mParts[i]->GetModel();
            BitFlags<u32> flags = *mParts[i]->GetModelFlagsPtr();
            mParts[i]->SwapChangingData(mChangingParts[i]->GetModel(),
                                        *mChangingParts[i]->GetModelFlagsPtr());
            mChangingParts[i]->SwapChangingData(model, flags);
            swapped[i] = 1;
        }
        mParts[i]->SetModelFlag(0xb, false);
    }
    for (u8 j = 0; j < 4; j++) {
        ERTexture *texture = mSkinParts[j].SwapChangingData(mChangingSkinParts[j].GetTexture());
        mChangingSkinParts[j].SwapChangingData(texture);
    }
    for (u8 k = 0; k < 15; k++) {
        if (!swapped[k])
            mParts[k]->ReapplySkin();
    }
}

// Welds the parts together again. With morphing, the strips are rebuilt from the lattices and
// the morph targets, and what they were built from is freed.
void SimModelTSC6::UpdateReweld(bool a, SimModelPart **parts)
{
    if (!parts)
        return;
    WeldChangedBodyParts(parts);
    for (u8 i = 0; i < 15; i++) {
        if (parts[i])
            parts[i]->RebuildModified();
    }
    if (!a)
        return;
    bool built = false;
    for (u8 j = 0; j < 15; j++) {
        if (parts[j] && parts[j]->GetModelFlag(8) && !parts[j]->GetModelFlag(2)
            && parts[j]->GetModel() && parts[j]->GetModel()->mModel) {
            parts[j]->GetModel()->mModel->BuildDisplayListStripsMorph();
            parts[j]->SetModelFlag(1, true);
            built = true;
        }
    }
    if (!built)
        return;
    for (u8 k = 0; k < 15; k++) {
        if (parts[k] && parts[k]->GetModel() && parts[k]->GetModel()->mModel) {
            parts[k]->GetModel()->mModel->ResetStripsMorph();
            parts[k]->GetModel()->mModel->ApplyLatticesToStripsMorph();
            parts[k]->GetModel()->mModel->ApplyMorphTargetsToStripsMorph();
            parts[k]->GetModel()->mModel->BuildDisplayListStripsMorph();
        }
    }
    DeallocateMorphResources(parts);
}

// Whether every model that can morph has let go of what it morphs with.
bool SimModelTSC6::AllMorphDataDeallocated()
{
    for (u32 part = GetBodyPartStart(); part <= (u32)GetBodyPartEnd(); part++) {
        if (GetModelPart((Character::eBodyPart)part)
            && GetModelPart((Character::eBodyPart)part)->mModel
            && (GetModelPart((Character::eBodyPart)part)->mModel->GetNumLattices()
                || GetModelPart((Character::eBodyPart)part)->mModel->IsWeldable())
            && !GetModelFlag((Character::eBodyPart)part, 2))
            return false;
    }
    return true;
}

// The parts an icon shows. BUG: sets 3 and 5 write three parts after asking for room for two.
void SimModelTSC6::GetImageModels(Sim::eImageModelSetType type, Character::eBodyPart *parts, u32 max,
                                  u32 &count)
{
    count = 0;
    switch ((u32)type) {
    case 0:
        GetPortraitModels(parts, max, count);
        break;
    case 1:
        GetSimHeadModels(parts, max, count);
        break;
    case 2:
        if (max >= 2) {
            parts[count++] = (Character::eBodyPart)0x1a;
            parts[count++] = (Character::eBodyPart)0x1c;
        }
        break;
    case 3:
        if (max >= 2) {
            parts[count++] = (Character::eBodyPart)0x1a;
            parts[count++] = (Character::eBodyPart)0x1c;
            parts[count++] = (Character::eBodyPart)0x1b;
        }
        break;
    case 4:
        if (max >= 2) {
            parts[count++] = (Character::eBodyPart)0x1a;
            parts[count++] = (Character::eBodyPart)0x1c;
        }
        break;
    case 5:
        if (max >= 2) {
            parts[count++] = (Character::eBodyPart)0x1a;
            parts[count++] = (Character::eBodyPart)0x1c;
            parts[count++] = (Character::eBodyPart)0x1d;
        }
        break;
    case 6:
        if (max >= 2) {
            parts[count++] = (Character::eBodyPart)0x1e;
            parts[count++] = (Character::eBodyPart)0x27;
        }
        break;
    case 7:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x1f;
        break;
    case 8:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x20;
        break;
    case 9:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x21;
        break;
    case 10:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x22;
        break;
    case 11:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x23;
        break;
    case 12:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x24;
        break;
    case 13:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x25;
        break;
    case 14:
        if (max >= 1)
            parts[count++] = (Character::eBodyPart)0x26;
        break;
    }
}

// The body shape's lattices, on the parts that take them and still have their morph data.
void SimModelTSC6::ApplyAllLatticeMorphs(SimModelPart **parts)
{
    if (!parts)
        return;
    EIStaticModel *models[15];
    for (u8 i = 0; i < 15; i++) {
        if (parts[i] && parts[i]->GetModelFlag(9) && !parts[i]->GetModelFlag(2)) {
            models[i] = parts[i]->GetModel();
            parts[i]->SetModelFlag(1, true);
        } else {
            models[i] = 0;
        }
    }
    MorphUtilities morph(models, GetSimDescriptionRef().GetSpecies());
    morph.ApplyAllLatticeMorphs(mSimDescription);
}

#ifdef NON_MATCHING
// 1 of 65 words differs: the game flips the high-resolution flag with xori. Two shapes tried.
// Holds the skin dataset while the four maps are put together.
void SimModelTSC6::CompositeAllSkin(SimTexturePart *parts)
{
    if (parts && mSimDescription) {
        EResource *dataset = 0;
        if (!GetSimDescriptionRef().GetFlag(1)) {
            u32 id = GetSimDescriptionRef().GetSkinTexturesDatasetID(!mHighResolution);
            if (_datasetman.GetSize(id))
                dataset = (EResource *)((EQuickdataManager &)_datasetman).AddRef(id, 0, 0);
        }
        for (u8 i = 0; i < 4; i++)
            parts[i].Composite();
        if (dataset)
            _datasetman.DelRef(dataset, 0);
    }
}
#endif

bool SimModelTSC6::VerifyRequiredModels(SimModelPart **parts)
{
    if (!parts)
        return false;
    bool valid = true;
    for (u8 i = 0; i < 15; i++) {
        if (parts[i])
            valid &= parts[i]->VerifyRequiredModels();
    }
    return valid;
}

void SimModelTSC6::DeallocateMorphResources(SimModelPart **parts)
{
    if (parts) {
        for (u8 i = 0; i < 15; i++) {
            if (parts[i])
                parts[i]->DeallocateMorphResources();
        }
    }
}

void SimModelTSC6::ApplyAllMorphTargets(bool a, SimModelPart **parts)
{
    if (parts) {
        for (u8 i = 0; i < 15; i++) {
            if (parts[i] && parts[i]->GetModelFlag(8))
                parts[i]->ApplyMorphTargets(a);
        }
    }
}
