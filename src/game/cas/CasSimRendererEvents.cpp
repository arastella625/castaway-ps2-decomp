// Split from CasSimRenderer.cpp: what a change to the Sim starts, and a clothing change's steps.
#include "game/cas/CasEvent.h"

// Inlined here, as in the event classes beside CasEvent's destructor. It comes before the
// events' headers, whose own inline destructors call it.
inline CasEvent::~CasEvent()
{
}

#include "game/cas/CasSimRenderer.h"

#include "engine/graphics/EGraphics.h"
#include "game/ESimsDataManager.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasSimState.h"
#include "game/cas/SimModelTSC6.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

inline CasEventMorphCharacter::~CasEventMorphCharacter() {}

// A finished change: the model has to be built again. A new body type also moves the body's
// sliders, which the screen hears about as three morphs.
void CasSimRenderer::HandleEventChangeCharacter(const CasEventChangeCharacter &event)
{
    switch (event.GetChangeType()) {
    case 0:
    case 1:
        break;
    case 2:
    case 3:
        mFlags.setFlag(3, true);
        mFlags.setFlag(11, true);
        mFlags.setFlag(15, event.GetBlockOnLoad());
        switch (event.GetPart()) {
        case 0:
        case 3:
            mFlags.setFlag(7, true);
            break;
        case 6:
        case 9:
            mFlags.setFlag(8, true);
            break;
        case 10:
        case 12:
            mFlags.setFlag(9, true);
            break;
        case 0x27: {
            CasMediator *mediator = mMediator;
            if (!mediator)
                break;
            CasSimDescription *sim = mediator->GetEditSimDescriptionInline();
            if (!sim)
                break;
            mFlags.setFlag(11, false);
            sim->SetBodyTypeMorphValues();
            mediator->PostEventInline(CasEventMorphCharacter(
                CasEventMorphCharacter::MORPH_REGION_0, sim->GetLatticeMorphValue((Sim::eLatticeMorphRegion)1)));
            mediator->PostEventInline(CasEventMorphCharacter(
                CasEventMorphCharacter::MORPH_REGION_1, sim->GetLatticeMorphValue((Sim::eLatticeMorphRegion)2)));
            mediator->PostEventInline(CasEventMorphCharacter(
                CasEventMorphCharacter::MORPH_REGION_3, sim->GetLatticeMorphValue((Sim::eLatticeMorphRegion)3)));
            break;
        }
        }
        break;
    }
}

// Only one Sim changes at a time. Step 0 sets the skeleton up and loads, at once or on the data
// thread; step 1 puts the new models in; step 2 lets go of the old ones.
void CasSimRenderer::UpdateClothingChange()
{
    if (mFlags[11] && !mFlags[13]) {
        if (StartClothingChange()) {
            mFlags.setFlag(11, false);
            if (!mFlags[15] && !mMediator->GetCAFTarget() && mMediator->GetNavTarget()
                && mMediator->GetNavTarget()->HasCharacterInSlot(mId)) {
                mMediator->GetNavTarget()->SetHandleInput(false);
                UIObjectBase::AptViewer_CallFunction("showAnimatedLoadingClock", 0, 0, 0, 0);
            }
        }
    }
    if (mClothingChange == -1)
        return;
    if (mClothingChange == 0) {
        if (s_changingSim)
            return;
        _pGfx->Flush();
        s_changingSim = this;
        mClothingChange = 1;
        SetupSimCommon(mFlags[12]);
        mFlags.setFlag(12, false);
        u32 count = GetNumAnimationsPerGender();
        for (u32 i = 0; i < count; i++) {
            if (s_nCasFemaleSimAnimations[i] == mIdleAnimation || s_nCasMaleSimAnimations[i] == mIdleAnimation) {
                mIdleAnimation = mAnimations[i];
                break;
            }
        }
        if (mFlags[15]) {
            mModel->ChangeClothing(true, false);
        } else {
            if (HasQueuedOperation())
                _simsdataman.FlushCommands();
            mFlags.setFlag(14, true);
            _simsdataman.QueueCASCommand(this, 2);
            return;
        }
    }
    if (mClothingChange == 1) {
        if (!mFlags[15]) {
            if (HasQueuedOperation())
                return;
            mModel->UseChangingModels();
        }
        s_changingSim = 0;
        mClothingChange = 2;
        if (!mFlags[15])
            return;
    }
    if (mClothingChange == 2) {
        if (!mFlags[15])
            mModel->DeallocateChangingData();
        mClothingChange = -1;
        mFlags.setFlag(13, false);
        mFlags.setFlag(3, true);
        mFlags.setFlag(15, false);
        if (!mFlags[15] && !mMediator->GetCAFTarget() && mMediator->GetNavTarget()
            && mMediator->GetNavTarget()->HasCharacterInSlot(mId)) {
            mMediator->GetNavTarget()->SetHandleInput(true);
            UIObjectBase::AptViewer_CallFunction("hideAnimatedLoadingClock", 0, 0, 0, 0);
        }
    }
}

// The Create-a-Sim poses each gender has.
u32 CasSimRenderer::GetNumAnimationsPerGender()
{
    return 39;
}
