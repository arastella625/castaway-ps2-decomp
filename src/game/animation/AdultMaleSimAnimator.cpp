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
