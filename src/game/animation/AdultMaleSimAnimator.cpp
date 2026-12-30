#include "game/animation/AdultMaleSimAnimator.h"

AdultMaleSimAnimator::~AdultMaleSimAnimator()
{
}

int AdultMaleSimAnimator::Initialize(cXPerson *person)
{
    AdultSimAnimator::Initialize(person);
    UpdateTranslationBones(*GetAnimController(), true);
    return 1;
}

void AdultMaleSimAnimator::CreateBoneTranslationTable()
{
    s_BoneTranslationIds[0] = 0x16;
    s_BoneTranslationIds[1] = 0x17;
    s_BoneTranslationIds[2] = 0x18;
    s_BoneTranslationIds[3] = 0x19;
    s_BoneTranslationIds[4] = 0x1a;
    s_BoneTranslationIds[5] = 0x1b;
    s_BoneTranslationData[0] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[1] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[2] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[3] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[4] = EVec3(0.0f, 0.0f, 0.005f);
    s_BoneTranslationData[5] = EVec3(0.0f, 0.0f, 0.005f);
}
