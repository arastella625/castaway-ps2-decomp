#include "game/ui/targets/cas/CAFTarget.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "game/PlumbBob.h"
#include "game/UIDB.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/CasSceneDefault.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// The marker over the selected Sim, as a model of its own.
class PlumbBobModel {
public:
    u8 pad_0x0[0xc];
    EVec3 mPos;        // 0x0c

    void Update();     // 0x33B060
    void Draw(ERC *rc); // 0x34E9A0
};

// Wii: CAFTargetPlumbBob, where the light on it comes from.
class CAFTargetPlumbBob {
public:
    static EVec3 kCARPlumbBobLightDir; // 0x511580
};

// The family screen always uses the default Create-a-Sim scene, and one mediator for all its
// Sims.
void CAFTarget::StartupMediator()
{
    if (!mFlags[6]) {
        CasMediator *mediator = &mCasMediator;
        mScene = new CasSceneDefault;
        mScene->AddRef();
        mScene->Init();
        if (mScene) {
            mediator->SetScene(mScene);
            mediator->AddListener(mScene);
        }
        mediator->SetCAFTarget(this);
        mediator->AddListener(this);
        _globals.mCasMode = mediator->GetCasMode();
        mButtonFilter = pushAptButtonFilterALL(mBankName);
        mediator->SetControllerFilterId(mButtonFilter, 0);
        mFlags.setFlag(6, true);
    }
}

void CAFTarget::Shutdown()
{
    if (mFlags[12] && !mFlags[11]) {
        if (mCASTarget)
            mCASTarget->Shutdown();
        mFlags.setFlag(11, true);
        field_0xfc = 0;
        if (mButtonFilter) {
            popAptButtonFilter(mButtonFilter);
            mButtonFilter = 0;
        }
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::FROM_CAS);
    }
}

void CAFTarget::UpdateSimAnimations()
{
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mRenderers[i])
            mRenderers[i]->Update(_dt);
    }
}

void CAFTarget::UpdateRenderer()
{
    if (mScene) {
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i])
                mRenderers[i]->Update(_dt);
        }
    }
}

void CAFTarget::Update()
{
    switch (mCAFMode) {
    case 0:
        if (mScene)
            mScene->Update(_dt);
        UpdateRenderer();
        break;
    case 1:
        if (mScene)
            mScene->Update(_dt);
        UpdateSelectorMode();
        UpdateRenderer();
        mPlumbBob->Update();
        break;
    case CAF_MODE_FIDGET:
        HandleCAS();
        mPlumbBob->Update();
        break;
    case CAF_MODE_DIALOG:
    case CAF_MODE_GAME:
        if (mScene)
            mScene->Update(_dt);
        break;
    }
}

void CAFTarget::DialogOKSelectionCallback(int selection)
{
    mCAFMode = (eCAFMode)0;
    SetFidgetModeForAllSims(false);
    ((UIDialog *)mDialog)->HideDialog();
}

// "No": the family screen goes back to what it was doing before it asked.
void CAFTarget::DialogNoSelectionCallback()
{
    switch (mDialogMode) {
    case 1:
        mCAFMode = (eCAFMode)0;
        SetFidgetModeForAllSims(false);
        if (!mFlags[14])
            mFlags.setFlag(14, true);
        AptViewer_CallFunction("cafRefresh", 0, 0, 0, 0);
        break;
    case 2:
        RefreshFlashUIScreen();
        if (CountFamilyMembersInline() == 0)
            mSelection = 1;
        else
            mSelection = 3;
        break;
    case 3:
        mSelection = 7;
        RefreshFlashUIScreen();
        break;
    default:
        mCAFMode = (eCAFMode)0;
        SetFidgetModeForAllSims(false);
        break;
    }
}

#ifdef NON_MATCHING
// 36 of 39 words differ, all from the loop's shape: the game keeps the position's return inside
// the loop and steps the index before its three tests. Tried: nested ifs, continue, a local for
// the renderer and for the array, the flag in the loop condition, and signed counters.
// The lowest standing place that no other Sim has.
int CAFTarget::PickFreeSimPositionNum(CasSimRenderer *renderer)
{
    if (!renderer)
        return 0;
    for (u32 position = 0; position < NghResFile::GetNumSimsPerFamily(); position++) {
        bool free = true;
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            CasSimRenderer *other = mRenderers[i];
            if (other && other != renderer && other->mPositionNum == position) {
                free = false;
                break;
            }
        }
        if (free)
            return position;
    }
    return 0;
}
#endif

void CAFTarget::ShutdownMediator()
{
    if (mFlags[6]) {
        SetHandleInput(false);
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i])
                mCasMediator.RemoveListener(mRenderers[i]);
            if (mSimStates[i])
                mCasMediator.RemoveListener(mSimStates[i]);
        }
        mFlags.setFlag(7, false);
        mFlags.setFlag(6, false);
    }
}

#ifdef NON_MATCHING
// 2 of 80 words differ: the game loads the mediator before the null scene for SetScene. Tried: a
// mediator local before and after the scene's block, the member itself, and the release as a
// block of its own and as RELEASE_INTERFACE.
// Asked every frame until it says yes, like Create-a-Sim's own, which it waits for first.
bool CAFTarget::IsShutdown()
{
    bool done = false;
    if (LoadingScreenStateMachine::IsFadedIn()) {
        if (field_0xfc == 0) {
            if (mCASTarget) {
                if (!mCASTarget->IsShutdown())
                    return false;
                delete mCASTarget;
                mCASTarget = 0;
            }
            field_0xfc++;
            if (mScene) {
                mCasMediator.RemoveListener(mScene);
                mCasMediator.SetScene(0);
            }
            if (mScene) {
                mScene->Release();
                mScene = 0;
            }
            CasMediator *mediator = &mCasMediator;
            mediator->RemoveListener(this);
            mediator->SetCAFTarget(0);
            UnLoadCAFUIScreen();
        } else {
            UIScreenManager *manager = _globals.mScreenManager;
            if (mUnloadingScreen == UISCREEN_NONE || !manager->IsScreenManaged(mUnloadingScreen)) {
                mUnloadingScreen = UISCREEN_NONE;
                done = true;
            }
        }
    }
    return done;
}
#endif

// The closing sequence shows the family in six poses, one after the other.
void CAFTarget::UpdateSimAnimationTracksForNewSlide(int slide)
{
    if (mScene) {
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i]) {
                u32 position = mScene->MapSimIndexToCrewPosition(i);
                EACTrack *track = mRenderers[i]->mAnimController.SetTrackAnim(
                    (eTrackFlags)1, CasSceneDefault::kSnapshotSimAnimations[slide][position], 0, 0.0f, 0);
                if (track)
                    track->field_0x11 = 1;
                EVec3 scale(1.0f);
                mRenderers[i]->mAnimController.Update(0, 0, scale);
            }
        }
    }
}

void CAFTarget::SetupSimsForCAF()
{
    if (mScene && !mScene->IsClosingSequenceStarted()) {
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i]) {
                u32 position = mScene->MapSimIndexToCrewPosition(i);
                EACTrack *track = mRenderers[i]->mAnimController.SetTrackAnim(
                    (eTrackFlags)1, CasSceneDefault::kSnapshotSimAnimations[0][position], -1, -1.0f, 0);
                if (track)
                    track->field_0x11 = 0;
                mRenderers[i]->SetProp(mScene->GetPropForSim(i), mScene->GetPropBoneForSim(i));
            }
        }
    }
}

// Opens Create-a-Sim over this screen for the first free slot.
void CAFTarget::EnterCAS()
{
    if (HasFreeSlot()) {
        bool found = false;
        int slot = 0;
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily() && !found; i++) {
            if (!HasCharacterInSlot(i)) {
                slot = i;
                found = true;
            }
        }
        mTargetParam = slot;
        if (mCASTarget && !mCASTarget->GetCASTarget()) {
            delete mCASTarget;
            mCASTarget = 0;
        }
        UIDB::UIDBSetInt("CAS_mode", 7);
        mCASTarget = new CASTargetTSC6(false);
        mCASTarget->GotoInitialScreen();
        SetCAFMode(CAF_MODE_FIDGET);
    }
}

void CAFTarget::EnterCASForEdit()
{
    if (mCASTarget && !mCASTarget->GetCASTarget()) {
        delete mCASTarget;
        mCASTarget = 0;
    }
    UIDB::UIDBSetInt("CAS_mode", 8);
    mCASTarget = new CASTargetTSC6(false);
    mCASTarget->GetCASTarget()->EnterCASEditMode(mSimStates[mTargetParam]);
    mCASTarget->GotoInitialScreen();
    SetCAFMode(CAF_MODE_FIDGET);
}

// Takes every worn clothing item out of the family's inventory and off the Sim that wears it.
void CAFTarget::DeleteAllClothingItemsInInventoryForAllSims()
{
    InventoryItems *inventory = InventoryItems::GetInitialFamilyInventory();
    if (inventory) {
        eastl::vector<ClothingItem *, eastl::allocator> items(static_cast<const eastl::allocator &>(eastl::allocator()));
        inventory->GetAllClothingItems(items);
        for (ClothingItem **i = items.begin(); i != items.end(); ++i) {
            ClothingItem *item = *i;
            if (item && item->field_0xc) {
                Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(item->field_0xc);
                if (neighbor && neighbor->mSelector) {
                    CasSimDescription *sim = (CasSimDescription *)neighbor->mSelector->mSimDescription;
                    if (sim) {
                        SimBodyPart *part = sim->GetBodyPart((Character::eBodyPart)item->bodyPart);
                        if (part->clothingItem == item) {
                            inventory->RemoveItemByInstanceID(part->clothingItem->GetInstanceID(), 1);
                            part->clothingItem = 0;
                        }
                    }
                }
            }
        }
    }
}

void CAFTarget::DrawTarget(ERC *rc)
{
    switch (mTargetState) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (mScene) {
            mScene->Draw(rc);
            for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
                if (mRenderers[i]) {
                    if (mTargetMode == 1) {
                        if (mTargetParam != i)
                            mRenderers[i]->Draw(rc);
                    } else {
                        mRenderers[i]->Draw(rc);
                    }
                }
            }
            DrawPlumbBob(rc);
        }
        break;
    case 2:
        if (mCASTarget && mCASTarget->IsTargetReady())
            mCASTarget->Draw(rc);
        break;
    }
}

// Draws the marker over the selected Sim's head: bone 16 of a person, bone 0 of a pet.
void CAFTarget::DrawPlumbBob(ERC *rc)
{
    if (mPlumbBob) {
        if (mPlumbBobLights.mNumDirectional == 0) {
            mPlumbBobLights.mNumPoints = 0;
            mPlumbBobLights.mNumDirectional = 1;
            mPlumbBobLights.mDirectional[0].mColor = PlumbBob::s_plumbBobParms.mColor;
            mPlumbBobLights.mDirectional[0].mDirection = CAFTargetPlumbBob::kCARPlumbBobLightDir;
            mPlumbBobLights.mAmbient = mPlumbBobLights.mDirectional[0].mColor * PlumbBob::s_plumbBobParms.mAmbient;
        }
        CasSimRenderer *renderer = mRenderers[mSelectedSlot];
        if (renderer) {
            EVec3 pos(0.0f);
            u32 bone = 0;
            if (renderer->mModel && renderer->mModel->GetSimDescription()) {
                switch (renderer->mModel->GetSimDescription()->GetSpecies()) {
                case 0:
                case 1:
                    bone = 0x10;
                    break;
                }
            }
            renderer->GetBonePos(bone, pos);
            mPlumbBob->mPos = pos;
            rc->Lights(mPlumbBobLights);
            mPlumbBob->Draw(rc);
        }
    }
}

#ifdef NON_MATCHING
// 0 of 126 words differ, but the two pointers to member functions in .rodata can be linked only
// with a `ptmf` line in rebuild/exceptions.txt, which is the owner's to add.
void CAFTarget::SpawnOKDialog(const u16 *text, const u16 *title)
{
    mCAFMode = CAF_MODE_DIALOG;
    SetFidgetModeForAllSims(false);
    ((UIDialog *)mDialog)->field_0x4 = 0;
    ((UIDialog *)mDialog)->field_0xc = 1;
    ((UIDialog *)mDialog)->mNumButtons = 1;
    ((UIDialog *)mDialog)->field_0x34 = _globals.GetNewUIString("ok", 0);
    ((UIDialog *)mDialog)->field_0x2c = text;
    ((UIDialog *)mDialog)->field_0x30 = title;
    ((UIDialog *)mDialog)->field_0x20 = 0;
    ((UIDialog *)mDialog)->mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &CAFTarget::DialogOKSelectionCallback);
    ((UIDialog *)mDialog)->mZeroInputFunctor =
        makeFunctor((CBFunctor0 *)0, *this, &CAFTarget::DialogNoSelectionCallback);
    ((UIDialog *)mDialog)->mClosedFunctor = makeFunctor((CBFunctor0 *)0, *(UIDialog *)mDialog, &UIDialog::DialogClosedCallback);
    ((UIDialog *)mDialog)->SpawnDialog();
}
#endif
