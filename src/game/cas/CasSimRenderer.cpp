#include "game/cas/CasSimRenderer.h"

#include "common/EString.h"
#include "engine/core/EApp.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EAnimManager.h"
#include "base/core/ewcs.h"
#include "game/UIDB.h"
#include "game/animation/AdultMaleSimAnimator.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimImageMaker.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimModelTSC6.h"
#include "game/level/EMidLotInstance.h"
#include "game/ui/targets/cas/CasEventSetMorphRegion.h"

// Wii: HasQueuedOperation. PS2 also inlines it in StartClothingChange.
inline bool CasSimRenderer::HasQueuedOperationInline() const
{
    if (mQueuedCount > 0)
        return true;
    return mFlags[14];
}

void CasSimRenderer::SetupSim()
{
    EString sex;
    if (mModel->GetSimDescription()->flags[0]) {
        sex = "male";
        mAnimations = s_nCasMaleSimAnimations;
    } else {
        sex = "female";
        mAnimations = s_nCasFemaleSimAnimations;
    }
    if (mFlags[0])
        mAnimController.SetTrackAnim((eTrackFlags)1, mAnimations[34], -1, -1.0f, 0);
    else
        mAnimController.SetTrackAnim((eTrackFlags)1, mAnimations[0], -1, -1.0f, 0);
    mAnimController.RestartTrack((eTrackFlags)1);
    field_0xc0 = 0;
}

// Builds the model for the Sim being edited, with a new skeleton pose when the sex changed, and
// a skin named after the Sim.
void CasSimRenderer::SetupSimCommon(bool newSpecies)
{
    CasSimDescription *current = mModel->GetSimDescription();
    CasSimDescription *edited = mMediator->GetEditSimDescriptionInline();
    if (edited) {
        int gender = SimModelTSC6::ConvertSpeciesToGenderIndex(edited->GetSpecies());
        if (!newSpecies && current) {
            if (gender != SimModelTSC6::ConvertSpeciesToGenderIndex(current->GetSpecies()))
                newSpecies = true;
        } else {
            newSpecies = true;
        }
        UIDB::UIDBSetInt("CAS_gender", gender);
        if (newSpecies) {
            edited->GetFlag(0);
            mAnimController.Shutdown();
            mAnimController.Init(0x1fb80af4, (eAnimatedObjectType)3, 0);
            mAnimController.SetModelScaler(1.0f / 4096.0f);
            mAnimController.SetGlobalSpeed(1.18f);
            AdultMaleSimAnimator::UpdateTranslationBones(mAnimController, edited->GetFlag(0));
            edited->SetFlag(1, false);
            mModel->Init(edited, !mFlags[0]);
            SetupSim();
            char first[0x20];
            char last[0x20];
            EString name;
            CopyWStringToCharStr(edited->firstName, first, 0x20);
            CopyWStringToCharStr(edited->lastName, last, 0x20);
            name.Format("%s_%s", first, last);
            name.MakeLegalSymbolName();
            mModel->CreateSkin(name.c_str());
        }
    }
}

// The model is built in Update; this only says how.
void CasSimRenderer::HandleEventInitCharacter(const CasEventInitCharacter &event)
{
    if (mId == event.getId()) {
        mFlags.setFlag(3, event.GetRenderCharacter());
        mFlags.setFlag(11, true);
        mFlags.setFlag(15, event.GetBlockOnLoad());
        if (!event.GetRenderCharacter())
            mFlags.setFlag(12, true);
    }
}

void CasSimRenderer::HandleEventResetCharacterDraw(const CasEventResetCharacterDraw &event)
{
    if (mId == event.GetCharID()) {
        mFlags.setFlag(3, event.GetRenderCharacter());
        mFlags.setFlag(11, true);
        mFlags.setFlag(15, event.GetBlockOnLoad());
        if (event.DidSpeciesChange())
            mFlags.setFlag(12, true);
    }
}

bool CasSimRenderer::AllMorphDataDeallocated()
{
    if (HasQueuedOperation())
        return false;
    if (mModel)
        return mModel->AllMorphDataDeallocated();
    return true;
}

ETexture *CasSimRenderer::CreateImage(Sim::eImageModelSetType models, u32 width, u32 height,
                                      u32 depth, u32 background)
{
    if (!mModel)
        return 0;
    Character::eSpecies species = mModel->GetSimDescription()->GetSpecies();
    SimImageMaker maker(mModel);
    maker.SetSpecies(species);
    maker.SetImageModels(models);
    maker.OverrideImageSize(width, height, depth);
    if (background)
        maker.OverrideBackground(background);
    return maker.CreateImage(false);
}

void CasSimRenderer::SetBaseOrient(const EMat4 &orient)
{
    *mBaseOrient = orient;
}

// Hides the prop the Sim had and shows the new one.
void CasSimRenderer::SetProp(EMidLotInstance *prop, u32 bone)
{
    if (mProp)
        mProp->mHidden = 1;
    mProp = prop;
    mPropBone = bone;
    if (prop)
        prop->mHidden = 0;
}

void CasSimRenderer::SetFaceImage(ETexture *image)
{
    if (image != mFaceImage) {
        DESTROY_GFX(mFaceImage);
        mFaceImage = image;
    }
}

void CasSimRenderer::GetBonePos(u32 bone, EVec3 &pos)
{
    EMat4 mat;
    mAnimController.CalcNodeOrient(bone, mat);
    pos = *(EVec3 *)mat.m[3];
}

void CasSimRenderer::SetPositionNum(u32 position)
{
    mPositionNum = position;
}

// Whether the Sim still waits for its clip; starts it once it is loaded.
bool CasSimRenderer::CheckPending()
{
    if (mPendingAnim) {
        if (!_animman.GetRef(mPendingAnim))
            return true;
        mAnimController.RestartTrack((eTrackFlags)1);
        field_0xc0 = 0;
        _animman.DelRef(mPendingAnim, (EResourceManager::DelRefMode)1);
        mPendingAnim = 0;
    }
    return false;
}

void CasSimRenderer::HandleEventMorphCharacter(const CasEventMorphCharacter &event)
{
    mModel->HandleEventMorphCharacter(event);
}

// Moves the face sliders to another region: the old one is wrapped up first.
void CasSimRenderer::HandleEventSetMorphRegion(const CasEventSetMorphRegion &event)
{
    switch (event.GetMorphRegion()) {
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        mModel->SetupPreMorphRegion(mMorphRegion);
        switch (event.GetMorphRegion()) {
        case 4:
            mMorphRegion = (Sim::eMorphTargetRegion)0;
            break;
        case 5:
            mMorphRegion = (Sim::eMorphTargetRegion)1;
            break;
        case 6:
            mMorphRegion = (Sim::eMorphTargetRegion)2;
            break;
        case 7:
            mMorphRegion = (Sim::eMorphTargetRegion)3;
            break;
        case 8:
            mMorphRegion = (Sim::eMorphTargetRegion)9;
            return;
        }
        mModel->SetupPostMorphRegion(mMorphRegion);
        break;
    }
}

int CasSimRenderer::HasQueuedOperation() const
{
    if (mQueuedCount > 0)
        return 1;
    return mFlags[14];
}

void CasSimRenderer::UpdateQueuedOperation()
{
    _pApp->IsCallingThread();
    if (mFlags[14] && mQueuedCount <= 0)
        mFlags.setFlag(14, false);
}

// False while an earlier change is still going on.
bool CasSimRenderer::StartClothingChange()
{
    if (HasQueuedOperationInline())
        return false;
    if (mClothingChange != -1)
        return false;
    mClothingChange = 0;
    mFlags.setFlag(13, true);
    return true;
}

void CasSimRenderer::ProcessDataManagerCommand(int command)
{
    if (command == 2)
        ChangeClothingOnOtherThread();
}

void CasSimRenderer::FreezeSimAnimations()
{
    mAnimationsFrozen = 1;
}

// The Sim's face on the status bar, drawn as a rectangle in the corner of the screen.
void CasSimRenderer::DrawFaceImage(ERC *erc)
{
    if (mFaceImage && mModel->GetSimDescription()) {
        erc->Texture(mFaceImage, 0);
        erc->Rect(EVec2(0.8f, 0.0f), EVec2(1.0f, 0.2f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        erc->Texture(0, 0);
    }
}

void CasSimRenderer::CharacterModelCached()
{
    mFlags.setFlag(4, true);
}
