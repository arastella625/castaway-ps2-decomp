#include "game/ui/targets/cas/CAFTarget.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/PlumbBob.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/CasSceneDefault.h"
#include "game/cas/CasEvents.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "engine/manager/EDatasetManager.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/HoodManager.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// PS2 inlines both events' destructors in HandleCAS: the vtable goes back in and the base
// destructor is called. Their out-of-line copies are in game/cas.
inline CasEventChangeFocus::~CasEventChangeFocus()
{
}

inline CasEventResetCharacterDraw::~CasEventResetCharacterDraw()
{
}

// Wii: CAFTargetPlumbBob, where the light on it comes from.
class CAFTargetPlumbBob {
public:
    static EVec3 kCARPlumbBobLightDir; // 0x511580
};

// The family's name, kept after the six slots.
static inline StringBuffer2 *FamilyNameBuffer()
{
    return *(StringBuffer2 **)&_gd.mCustomChars[6];
}

// Loads what Create-a-Sim's grids and idles need, starts the mediator, empties every slot and
// fills it again from the saved family, takes the family's name and puts the camera on the
// family.
void CAFTarget::Init(bool a)
{
    CASTargetTSC6::PreloadGridIconShaders();
    CASTargetTSC6::PreloadIdleAnimations();
    GetSoundPlayer()->SetGameMode(4);
    StartupMediator();
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        mSimStates[i] = 0;
        mRenderers[i] = 0;
        SetHasCharacterInSlot(i, false);
    }
    for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
        SetHasCharacterInSlot(i, false);
        if (_gd.mCustomChars[i].IsSimInSlot())
            AddFamilyMember(i);
    }
    // Read from _gd each time, as the game does (the Wii's GetFamilyName accessor).
    if (FamilyNameBuffer() && FamilyNameBuffer()->length() > 0)
        mFamilyName.copy(*FamilyNameBuffer());
    mCasMediator.PostEvent(CasEventChangeFocus(0x31, 0, field_0xd0, field_0xd4));
    SetHandleInput(true);
}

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

// Once the mediator runs, the slot's saved Sim joins the screen unless the slot already has one.
void CAFTarget::AddFamilyMember(int slot)
{
    if (mFlags[6]) {
        CasSimDescription *desc = _gd.mCustomChars[slot].GetCustomSimDescription();
        if (!mSimStates[slot] && !mRenderers[slot])
            SaveNewCharacter(*desc, slot, false);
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
    UpdateRendererInline();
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

// The answer to the question mDialogMode names, 0 for yes: throw the family away and leave,
// delete the selected Sim, or go on to the game.
void CAFTarget::DialogYesNoSelectionCallback(int selection)
{
    switch (mDialogMode) {
    case 1:
        if (selection == 0) {
            Family *family = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
            if (family) {
                HoodManager::EvictFamily(family->GetHouseNumber(), true);
                GetNeighborhood()->RemoveFamily(family);
            }
            mFlags.setFlag(15, false);
            mCAFMode = CAF_MODE_GAME;
            SetFidgetModeForAllSims(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)2);
        } else {
            mCAFMode = (eCAFMode)0;
            SetFidgetModeForAllSims(false);
            if (!mFlags[14])
                mFlags.setFlag(14, true);
            AptViewer_CallFunction("cafRefresh", 0, 0, 0, 0);
        }
        break;
    case 2:
        if (selection == 0) {
            mCasMediator.RemoveListener(mSimStates[mSelectedSlot]);
            mCasMediator.RemoveListener(mRenderers[mSelectedSlot]);
            delete mSimStates[mSelectedSlot];
            mSimStates[mSelectedSlot] = 0;
            delete mRenderers[mSelectedSlot];
            mRenderers[mSelectedSlot] = 0;
            SetHasCharacterInSlot(mSelectedSlot, false);
            mSelectedSlot = LastFilledFamilyMemberSlotInline();
            mCasMediator.SetSimState(mSimStates[mSelectedSlot]);
            RefreshFlashUIScreen();
        } else {
            RefreshFlashUIScreen();
        }
        if (CountFamilyMembersInline() == 0)
            mSelection = 1;
        else
            mSelection = 3;
        break;
    case 3:
        if (selection == 0) {
            SaveCASDataToNeighborhood();
            _globals.mTransitionType = 1;
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x21);
            SetCAFMode(CAF_MODE_GAME);
        } else {
            mSelection = 7;
            RefreshFlashUIScreen();
        }
        break;
    default:
        mCAFMode = (eCAFMode)0;
        SetFidgetModeForAllSims(false);
        break;
    }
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
                // A temporary: with EVec3's copy constructor a named local would be copied first.
                mRenderers[i]->mAnimController.Update(0, 0, EVec3(1.0f));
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

// Create-a-Sim opened from the family screen, a step at a time (mTargetState): 0 hides the
// screen and focuses the camera on the Sim, 1 waits for the camera and opens Create-a-Sim for a
// new Sim or the one being edited, 2 waits for it to finish, 4 and 5 turn the camera back, 3
// saves the Sim (new, or over the slot's copy) and closes Create-a-Sim, 6 waits until no Sim
// is still changing clothes, and 7 brings the family screen back. Wii also runs the TRC
// monitor at most steps; PS2 has none.
void CAFTarget::HandleCAS()
{
    switch (mTargetState) {
    case 0:
        SetHandleInput(false);
        if (mScene)
            mScene->Update(_dt);
        if (mTargetMode == 0) {
            EResource *resource = _datasetman.AddRef("af_ranger", 0, 0);
            if (resource)
                _datasetman.DelRef(resource, 0);
            mCasMediator.PostEvent(CasEventChangeFocus(0x31, 1, field_0xd0, field_0xd4));
        } else if (mTargetMode == 1) {
            mCasMediator.PostEvent(CasEventChangeFocus(0x31, 2, field_0xd0, field_0xd4));
        }
        HideFlashUIScreen();
        mTargetState = (eCAFTargetState)1;
        break;
    case 1:
        if (mScene)
            mScene->Update(_dt);
        if (!mScene->IsCameraMoving()) {
            mTargetState = (eCAFTargetState)2;
            if (mTargetMode == 0) {
                mSelection = 1;
                EnterCAS();
            } else if (mTargetMode == 1) {
                mSelection = 2;
                EnterCASForEdit();
            }
        }
        break;
    case 2:
        if (mCASTarget && mCASTarget->IsTargetDone() && !mCASTarget->IsShuttingDown()) {
            UIDB::UIDBSetInt("CAS_mode", 6);
            mTargetState = (eCAFTargetState)4;
            mCASTarget->Shutdown();
        }
        break;
    case 4:
        mCasMediator.PostEvent(CasEventChangeFocus(0x31, 0, 1, field_0xd4));
        mTargetState = (eCAFTargetState)5;
        break;
    case 5:
        if (mScene)
            mScene->Update(_dt);
        if (!mScene->IsCameraMoving())
            mTargetState = (eCAFTargetState)3;
        break;
    case 3:
        if (mScene)
            mScene->Update(_dt);
        if (mCASTarget->IsShutdown()) {
            if (mCASTarget->ShouldSaveCharacter()) {
                CasSimDescription *desc = mCASTarget->mSimStates[0]->GetSimDescription();
                if (!desc)
                    return;
                int mode = mTargetMode;
                int slot = mTargetParam;
                if (mode == 0) {
                    SaveNewCharacter(*desc, slot, true);
                    mCasMediator.PostEvent(CasEventChangeFocus(0x31, 0, field_0xd0, field_0xd4));
                } else if (mode == 1) {
                    CasSimDescription *old = mSimStates[slot]->GetSimDescription();
                    if (old)
                        old->CopyFrom(*desc);
                    mCasMediator.PostEvent(CasEventResetCharacterDraw(false, true, slot, false));
                    mCasMediator.PostEvent(CasEventChangeFocus(0x31, 0, field_0xd0, field_0xd4));
                }
            }
            if (mCASTarget)
                delete mCASTarget;
            mCASTarget = 0;
            ResetCharacterRotations();
            UpdateRendererInline();
            mTargetState = (eCAFTargetState)6;
        }
        break;
    case 6: {
        if (mScene)
            mScene->Update(_dt);
        UpdateRendererInline();
        bool done = true;
        if (mScene) {
            for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
                if (mRenderers[i] && mRenderers[i]->IsChangingClothes())
                    done = false;
            }
        }
        if (done)
            mTargetState = (eCAFTargetState)7;
        break;
    }
    case 7:
        SetCAFMode((eCAFMode)0);
        SetupSimsForCAF();
        RefreshFlashUIScreen();
        SetHandleInput(true);
        break;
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

// Wii: GetBtnPressed(mask, 0), inlined on PS2: the player's buttons pressed this frame.
static inline bool SelectorButtonPressed(EController *controller, u32 mask)
{
    return controller->GetBtnResult(controller->GetBtnPressedMask(0), false, mask);
}

// The Sim picker: right and left step through the filled slots (wrapping, never past the last
// filled one), back leaves the picker, and confirm edits the Sim, or asks before deleting it or
// before starting with it. Wii also takes a second button for each step.
void CAFTarget::UpdateSelectorMode()
{
    if (!mFlags[13])
        return;
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (!controller)
        return;
    int last = LastFilledFamilyMemberSlot();
    int start = mSelectedSlot;
    if (SelectorButtonPressed(controller, 0x2000)) {
        do {
            if (++mSelectedSlot > last)
                mSelectedSlot = 0;
            if (mSelectedSlot == start)
                return;
        } while (!HasCharacterInSlot(mSelectedSlot));
    } else if (SelectorButtonPressed(controller, 0x8000)) {
        do {
            if (--mSelectedSlot < 0)
                mSelectedSlot = last;
            if (mSelectedSlot == start)
                return;
        } while (!HasCharacterInSlot(mSelectedSlot));
    } else if (SelectorButtonPressed(controller, 0x10)) {
        if (mSelection == 8)
            mSelection = 7;
        ExitSimSelectorMode();
    } else if (SelectorButtonPressed(controller, 0x40)) {
        switch (mSelection) {
        case 2:
            if (mSimStates[mSelectedSlot]) {
                SetTargetState(mSimStates[mSelectedSlot]->GetSimDescription()->GetSpecies(),
                               (eCharacterTargetMode)1, (eCAFTargetState)0, mSelectedSlot);
                mCasMediator.SetSimState(mSimStates[mSelectedSlot]);
                mCasMediator.SetSimRenderer(mRenderers[mSelectedSlot]);
                SetCAFMode(CAF_MODE_FIDGET);
            }
            break;
        case 3:
            SpawnYesNoDialog(CAF_DIALOG_DELETE_SIM, _globals.GetNewUIString("car_delete_sim_prompt", 0),
                             (const u16 *)"", 1);
            break;
        case 8:
            SpawnYesNoDialog(CAF_DIALOG_INITIAL_SIM,
                             _globals.GetNewUIString("car_choose_initial_sim_prompt", 0), (const u16 *)"", 1);
            break;
        }
    }
}

// The scene, then each slot's Sim placed where the scene puts its crew position (freeing the
// morph data a Sim no longer needs), then, once the closing sequence starts, a black rectangle
// over the screen at the scene's fade. Wii draws it white.
void CAFTarget::DrawRenderer(ERC *rc)
{
    if (!mScene)
        return;
    mScene->Draw(rc);
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mRenderers[i]) {
            EMat4 orient;
            u32 position = mScene->MapSimIndexToCrewPosition(mRenderers[i]->mPositionNum);
            mScene->GetSimOrient(position, orient);
            mRenderers[i]->SetBaseOrient(orient);
            mRenderers[i]->Draw(rc);
            if (!mRenderers[i]->AllMorphDataDeallocated())
                DeallocateMorphResources(i);
        }
    }
    _globals.mDefaultShader->Select(rc, 0);
    if (mScene && mScene->IsClosingSequenceStarted())
        rc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                 EVec4(0.0f, 0.0f, 0.0f, mScene->GetSceneFade()), 0.0f);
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

// Saves each filled slot's Sim and marks the others empty, names the family (the typed name, or
// the first Sim's last name) and saves the neighbourhood. "MEM_source" 5 skips all of it.
bool CAFTarget::SaveCASDataToNeighborhood()
{
    bool result = true;
    if (UIDB::UIDBGetInt("MEM_source") != 5) {
        int first = NghResFile::GetNumSimsPerFamily();
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
            if (HasCharacterInSlot(i)) {
                if (i < first)
                    first = i;
                SaveCharToFamilySlot(i);
            } else {
                // Wii: SetSimInSlot(false).
                _gd.mCustomChars[i].mInSlot = 0;
            }
        }
        if (first < (int)NghResFile::GetNumSimsPerFamily()) {
            // After the slots: the family's name.
            StringBuffer2 *name = *(StringBuffer2 **)&_gd.mCustomChars[6];
            if (name) {
                if (mFamilyName.length() > 0)
                    name->copy(mFamilyName);
                else
                    name->copy(_gd.mCustomChars[first].GetCustomSimDescription()->lastName);
            }
            if (_gd.SaveCreateAFamily(true, mSelectedSlot)) {
                mFlags.setFlag(15, true);
                GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
            }
        } else {
            result = false;
        }
    }
    return result;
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
            rc->Lights(&mPlumbBobLights);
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
