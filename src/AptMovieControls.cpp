// The part of AptMovie.cpp that needs a file of its own (see there).
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "Apt.h"

void AptMovie::doFrameControls(AptDisplayList *list, AptCIH *cih, int frame)
{
    for (int i = 0; i < mFrames[frame].mControlCount; i++) {
        AptControl *control = mFrames[frame].mControls[i];
        if (control->mType == AptControlType_InitActions && control->mInit.mSprite >= 0) {
            AptActionSetup setup;
            void *base = gAptActionInterpreter.PrepareForExecution(&setup);
            AptCharacterInst *animation = cih ? cih->getRootAnimation()->getAnimationInst() : 0;
            gAptActionInterpreter.runStream(control->mInit.mActions, cih, -1, animation);
            control->mInit.mSprite = -control->mInit.mSprite;
            gAptActionInterpreter.CleanupAfterExecution(base, &setup);
        }
    }
    for (int j = 0; j < mFrames[frame].mControlCount; j++) {
        AptControl *control = mFrames[frame].mControls[j];
        switch (control->mType) {
        case AptControlType_Actions:
        case AptControlType_Label:
        case 7:
        case AptControlType_InitActions:
            break;
        case AptControlType_Background:
            if (!gbBackgroundColorSet) {
                gAptFuncs.mSetBackgroundColour(control->mColour);
                gbBackgroundColorSet = 1;
            }
            break;
        case AptControlType_Place:
            cih->mCharacterInst->mCharacter->mOwner->mAnimation.ExecuteInitActions(cih, control->mPlace.mCharacter);
            list->placeObject(&control->mPlace, cih);
            break;
        case AptControlType_Remove:
            list->removeObject(&control->mRemove);
            break;
        case AptControlType_Sound:
            gAptFuncs.mStartSound(
                cih->mCharacterInst->mCharacter->mOwner->mAnimation.mCharacters[control->mSound]->mSound, 0);
            break;
        }
    }
}
