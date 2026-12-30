// SimModelTSC6's two passes over the parts each part is welded to: loading the changed ones and
// welding the vertices they share.

#include "game/cas/CasUtils.h"
#include "game/cas/SimModelPart.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimModelTSC6Inline.h"

// Makes a new part for each one whose model is no longer the one the description asks for, and
// for every part welded to one of those, then loads them. UseChangingModels swaps them in.
// Returns whether there was anything to change.
bool SimModelTSC6::PrepareChangingModels()
{
    bool changed = false;
    if (mChangingParts || mChangingSkinParts)
        DeallocateChangingData();
    mChangingParts = new SimModelPart *[15];
    for (int part = 0x1a; part <= 0x28; part++) {
        u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
        mChangingParts[index] = 0;
        if (mParts[index]->GetCurrentModelID() != mParts[index]->GetExpectedModelID()
            || mParts[index]->GetModelFlag(1)) {
            changed = true;
            mChangingParts[index] = SimModelPart::CreateInstance((Character::eBodyPart)part);
            mChangingParts[index]->Init(this, false);
            mChangingParts[index]->SetSimDescription(GetSimDescriptionRef());
            mChangingParts[index]->SetModelFlag(0xb, true);
        }
    }

    bool visited[15];
    for (u8 i = 0; i < 15; i++)
        visited[i] = false;
    bool added;
    do {
        added = false;
        for (int part = 0x1a; part <= 0x28; part++) {
            u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
            if (mChangingParts[index] && !visited[index]) {
                u32 connections[3];
                u32 count = 0;
                mChangingParts[index]->GetWeldableBodyPartConnections(connections, count, 3);
                for (u32 i = 0; i < count; i++) {
                    if (connections[i] != 0x7f) {
                        u8 other = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)connections[i]);
                        if (!mChangingParts[other]) {
                            changed = true;
                            added = true;
                            mChangingParts[other] =
                                SimModelPart::CreateInstance((Character::eBodyPart)connections[i]);
                            mChangingParts[other]->Init(this, false);
                            mChangingParts[other]->SetSimDescription(GetSimDescriptionRef());
                            mChangingParts[other]->SetModelFlag(0xb, true);
                        }
                    }
                }
                visited[index] = true;
            }
        }
    } while (added);

    mChangingSkinParts = new SimTexturePart[4];
    mChangingSkinParts[0].Init(this, (Sim::eSimPartsMapLocation)0, CasSimDescription::s_SimPartsMapNames[0]);
    mChangingSkinParts[1].Init(this, (Sim::eSimPartsMapLocation)1, CasSimDescription::s_SimPartsMapNames[1]);
    mChangingSkinParts[2].Init(this, (Sim::eSimPartsMapLocation)2, CasSimDescription::s_SimPartsMapNames[2]);
    mChangingSkinParts[3].Init(this, (Sim::eSimPartsMapLocation)3, CasSimDescription::s_SimPartsMapNames[3]);
    for (u32 i = 0; i < 4; i++)
        mChangingSkinParts[i].Create(mSkinParts[i].GetBaseName(), mSkinParts[i].IsHighRes());
    for (u8 i = 0; i < 15; i++) {
        if (mChangingParts[i])
            mChangingParts[i]->ChangeModel(mParts[i]->GetExpectedModelID(), false, false, false);
    }
    return changed;
}

// Welds every changed part to its neighbours, each pair once.
void SimModelTSC6::WeldChangedBodyParts(SimModelPart **parts)
{
    if (parts) {
        u32 connections[3];
        bool welded[15][15];
        u32 count;
        for (u8 i = 0; i < 15; i++) {
            for (u8 j = 0; j < 15; j++)
                welded[i][j] = false;
        }
        for (u8 i = 0; i < 15; i++) {
            if (parts[i] && parts[i]->GetModelFlag(1)) {
                count = 0;
                parts[i]->GetWeldableBodyPartConnections(connections, count, 3);
                for (u32 j = 0; j < count; j++) {
                    if (connections[j] != 0x7f) {
                        u8 other = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)connections[j]);
                        if (!welded[i][other] && !welded[other][i]) {
                            parts[i]->WeldSharedVertices((Character::eBodyPart)connections[j], false);
                            welded[i][other] = true;
                            welded[other][i] = true;
                        }
                    }
                }
            }
        }
    }
}
