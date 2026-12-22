// Wii: AptMovie.cpp, a sprite's timeline. In the game's order; doFrameControls has a file of its
// own (AptMovieControls.cpp) because the rebuild takes one switch table per object.
#define APTANIMATION_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "_Apt.h"
#include "AptInteger.h"
#include "Apt.h"
#include "EAStringC.h"

#define FIXUP(type, pointer)                         \
    if (pointer)                                     \
    (pointer) = (type)((int)data + (int)(pointer))
#define UNFIX(type, pointer)                         \
    if (pointer)                                     \
    (pointer) = (type)((int)(pointer) - (int)data)

void AptMovie::resolve(unsigned char *data, AptConstFile *constants, int *count)
{
    mLabels = new AptNativeHash(2);
    FIXUP(Frame *, mFrames);
    for (int i = 0; i < mFrameCount; i++) {
        FIXUP(AptControl **, mFrames[i].mControls);
        for (int j = 0; j < mFrames[i].mControlCount; j++) {
            FIXUP(AptControl *, mFrames[i].mControls[j]);
            switch (mFrames[i].mControls[j]->mType) {
            case AptControlType_Actions:
                FIXUP(unsigned char *, mFrames[i].mControls[j]->mStream);
                AptActionInterpreter::resolveStream(mFrames[i].mControls[j]->mStream, data, constants, count);
                break;
            case AptControlType_InitActions:
                FIXUP(unsigned char *, mFrames[i].mControls[j]->mInit.mActions);
                AptActionInterpreter::resolveStream(mFrames[i].mControls[j]->mInit.mActions, data, constants, count);
                break;
            case AptControlType_Place: {
                FIXUP(char *, mFrames[i].mControls[j]->mPlace.mName);
                FIXUP(AptEventActionSet *, mFrames[i].mControls[j]->mPlace.mActions);
                AptEventActionSet *set = mFrames[i].mControls[j]->mPlace.mActions;
                if (set) {
                    FIXUP(AptEventAction *, set->mActions);
                    for (int k = 0; k < set->mCount; k++) {
                        FIXUP(unsigned char *, set->mActions[k].mStream);
                        AptActionInterpreter::resolveStream(set->mActions[k].mStream, data, constants, count);
                    }
                }
                break;
            }
            case AptControlType_Label: {
                FIXUP(char *, mFrames[i].mControls[j]->mLabel);
                EAStringC label(mFrames[i].mControls[j]->mLabel);
                mLabels->Set(&label, AptInteger::Create(i));
                break;
            }
            }
        }
    }
}

#ifdef NON_MATCHING
// 167 of 188 words aligned (ours has 192): ours keeps the tag in another register, so the cases'
// ends don't share code.
// Matches with the tools Apt was built with: GNU as, and -mvu0-use-vf0-vf31 for the compiler.
void AptMovie::unresolve(unsigned char *data, int *count)
{
    for (int i = 0; i < mFrameCount; i++) {
        for (int j = 0; j < mFrames[i].mControlCount; j++) {
            switch (mFrames[i].mControls[j]->mType) {
            case AptControlType_Actions:
                AptActionInterpreter::unresolveStream(mFrames[i].mControls[j]->mStream, data, count);
                UNFIX(unsigned char *, mFrames[i].mControls[j]->mStream);
                break;
            case AptControlType_InitActions:
                AptActionInterpreter::unresolveStream(mFrames[i].mControls[j]->mInit.mActions, data, count);
                UNFIX(unsigned char *, mFrames[i].mControls[j]->mInit.mActions);
                if (mFrames[i].mControls[j]->mInit.mSprite < 0)
                    mFrames[i].mControls[j]->mInit.mSprite = -mFrames[i].mControls[j]->mInit.mSprite;
                break;
            case AptControlType_Place: {
                AptEventActionSet *set = mFrames[i].mControls[j]->mPlace.mActions;
                if (set) {
                    for (int k = 0; k < set->mCount; k++) {
                        AptActionInterpreter::unresolveStream(set->mActions[k].mStream, data, count);
                        UNFIX(unsigned char *, set->mActions[k].mStream);
                    }
                    UNFIX(AptEventAction *, set->mActions);
                }
                UNFIX(char *, mFrames[i].mControls[j]->mPlace.mName);
                UNFIX(AptEventActionSet *, mFrames[i].mControls[j]->mPlace.mActions);
                break;
            }
            case AptControlType_Label:
                UNFIX(char *, mFrames[i].mControls[j]->mLabel);
                break;
            }
            UNFIX(AptControl *, mFrames[i].mControls[j]);
        }
        UNFIX(AptControl **, mFrames[i].mControls);
    }
    UNFIX(Frame *, mFrames);
    if (mLabels) {
        mLabels->DestroyGCPointers();
        delete mLabels;
        mLabels = 0;
    }
}
#endif

void AptMovie::DoTemporaryFrameControls(AptPseudoDisplayList *list, int frame)
{
    AptCIH *sprite = list->GetParentSprite();
    for (int i = 0; i < mFrames[frame].mControlCount; i++) {
        AptControl *control = mFrames[frame].mControls[i];
        switch (control->mType) {
        case AptControlType_Actions:
        case AptControlType_Label:
        case AptControlType_Background:
        case 7:
        case AptControlType_InitActions:
            break;
        case AptControlType_Place: {
            AptPseudoCIHT *before;
            AptPseudoCIHT *found;
            AptCharacter *character = 0;
            AptControlPlaceObject2 *place = &control->mPlace;
            list->FindInst(control->mPlace.mDepth, &before, &found);
            if (control->mPlace.mCharacter != -1)
                character = sprite->mCharacterInst->mCharacter->mOwner->mAnimation.mCharacters[control->mPlace.mCharacter];
            if (found && control->mPlace.mCharacter == -1) {
                found->mData->mMatrix = place->mFlags & 4 ? &place->mMatrix : found->mData->mMatrix;
                found->mData->mCXForm = place->mFlags & 8 ? &place->mCXForm : found->mData->mCXForm;
                found->mData->mActions = place->mFlags & 0x80 ? place->mActions : found->mData->mActions;
                found->mData->mRatio = place->mFlags & 0x10 ? place->mRatio : found->mData->mRatio;
                found->mData->mFlags |= place->mFlags;
            } else {
                list->Insert(new AptPseudoCIHT(control, frame, control->mPlace.mDepth, character));
            }
            break;
        }
        case AptControlType_Remove:
            list->Insert(new AptPseudoCIHT(control, frame, control->mRemove.mDepth, 0));
            break;
        case AptControlType_Sound:
            if (sprite && frame == 0)
                gAptFuncs.mStartSound(
                    sprite->mCharacterInst->mCharacter->mOwner->mAnimation.mCharacters[control->mSound]->mSound, 0);
            break;
        }
    }
}

void AptMovie::runFrameActions(AptCIH *cih, int frame)
{
    for (int i = 0; i < mFrames[frame].mControlCount; i++) {
        AptControl *control = mFrames[frame].mControls[i];
        if (control->mType == AptControlType_Actions) {
            AptActionSetup setup;
            void *base = gAptActionInterpreter.PrepareForExecution(&setup);
            AptCharacterInst *animation = cih ? cih->getRootAnimation()->getAnimationInst() : 0;
            gAptActionInterpreter.runStream(control->mStream, cih, -1, animation);
            gAptActionInterpreter.CleanupAfterExecution(base, &setup);
        }
    }
}

void AptMovie::queueFrameActions(AptCIH *cih, int frame)
{
    for (int i = 0; i < mFrames[frame].mControlCount; i++) {
        AptControl *control = mFrames[frame].mControls[i];
        if (control->mType == AptControlType_Actions)
            gpPool->addActionBack((AptActionBlock *)&control->mStream, cih, gNullInput);
    }
}

int AptMovie::labelToFrame(const EAStringC *label)
{
    AptValue *frame = mLabels->Lookup(label);
    if (frame)
        return frame->toInteger();
    return -1;
}
