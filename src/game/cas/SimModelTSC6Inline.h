#ifndef GAME_CAS_SIMMODELTSC6INLINE_H
#define GAME_CAS_SIMMODELTSC6INLINE_H

#include "game/cas/CasUtils.h"
#include "game/cas/SimModelPart.h"
#include "game/cas/SimModelTSC6.h"

inline void SimModelTSC6::SetSimModelPart(Character::eBodyPart part, SimModelPart *model)
{
    mParts[CasUtils::GetBodyPartIndexInline(part)] = model;
}

inline SimModelPart *SimModelTSC6::GetSimModelPartInline(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)];
}

inline SimModelPart *SimModelTSC6::GetChangingSimModelPart(Character::eBodyPart part)
{
    SimModelPart *model;
    if (!mChangingParts) {
        model = 0;
    } else {
        u8 index = CasUtils::GetBodyPartDBIndexInline(part);
        model = 0;
        if (index != 0x7f)
            model = mChangingParts[index];
    }
    return model;
}

inline EIStaticModel *SimModelTSC6::GetChangingModelPart(Character::eBodyPart part)
{
    if (!mChangingParts)
        return 0;
    u8 index = CasUtils::GetBodyPartDBIndexInline(part);
    if (index != 0x7f)
        return mChangingParts[index] ? mChangingParts[index]->GetModel() : 0;
    return 0;
}

#endif
