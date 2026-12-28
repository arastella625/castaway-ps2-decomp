#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/GameData.h"
#include "game/SimCache.h"
#include "game/UIDB.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasNpcEditor.h"
#include "game/cas/CasSimState.h"
#include "game/cas/SimModelPart.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/CasUtils.h"
#include "engine/manager/EDatasetManager.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/simulator/core/UIDialog.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/cas/CasEventResetCharacter.h"
#include "game/ui/targets/cas/CasEventSetMorphRegion.h"
#include "game/ui/targets/cas/CasEventStoreCharacter.h"
#include "game/ui/targets/cas/CASGridTarget.h"
#include "game/simulator/core/ClothingItem.h"

// What each screen does with the button that was pressed. The event classes' files have the
// destructors; these callers contain them.
inline CasEventResetCharacter::~CasEventResetCharacter()
{
}

inline CasEventSetMorphRegion::~CasEventSetMorphRegion()
{
}

inline CasEventStoreCharacter::~CasEventStoreCharacter()
{
}

inline CasEventInitCharacter::~CasEventInitCharacter()
{
}

// The event keeps its own copy of the Sim.
inline CasEventInitCharacter::CasEventInitCharacter(CasSimDescription &description, bool render, int id, bool block)
    : mSimDescription(0), mRenderCharacter(render), mId(id), mBlockOnLoad(block)
{
    SetCategory(CATEGORY_INIT_CHARACTER);
    mSimDescription = new CasSimDescription(description);
}

void CASTargetTSC6::OnButtonSelect(const char *value)
{
    if (mFlags[10]) {
        eCASMenuButtons button = (eCASMenuButtons)AtoI(value);
        switch (mCurrentState.mScreenID) {
        case 0:
            OnButtonSelect_GenderScreen(button);
            break;
        case SCREEN_MAIN:
            OnButtonSelect_MainScreen(button);
            break;
        case SCREEN_BODY:
            OnButtonSelect_BodyScreen(button);
            break;
        case SCREEN_BODY_MORPH_BODY:
            OnButtonSelect_BodyMorphBodyScreen(button);
            break;
        case SCREEN_BODY_MORPH_HEAD:
            OnButtonSelect_BodyMorphHeadScreen(button);
            break;
        case SCREEN_PET_MAIN:
            OnButtonSelect_FashionScreen(button);
            break;
        case 7:
            OnButtonSelect_FashionHeadScreen(button);
            break;
        case 8:
            OnButtonSelect_FashionTopScreen(button);
            break;
        case 9:
            OnButtonSelect_FashionBottomScreen(button);
            break;
        case 10:
            OnButtonSelect_FashionAccessoriesScreen(button);
            break;
        case 11:
            OnButtonSelect_FashionDesignScreen(button);
            break;
        case 15:
            break;
        }
        BroadcastNewFocus();
    }
}

void CASTargetTSC6::OnButtonSelect_MainScreen(eCASMenuButtons button)
{
    switch (button) {
    case 0:
        OverlayNewFlashScreen(SCREEN_BODY, 0);
        break;
    case 1:
        OverlayNewFlashScreen(SCREEN_PET_MAIN, 0);
        break;
    case 2:
        OverlayPersonalScreen(true);
        break;
    case 3:
        OverlayNewFlashScreenHidePrevious(SCREEN_KEYBOARD, 0);
        LaunchKeyboard();
        break;
    case 4:
        UIDB::UIDBSetString("FamilyName", UIDB::UIDBGetString("Player1LastName"));
        BackoutAndShutdown(true);
        break;
    case BUTTON_BACK:
    default:
        if (mMediator->GetCasMode() == 8) {
            BackoutAndShutdown(false);
        } else if (mMediator->GetCasMode() == 7) {
            OverlayArchetypeScreen();
            RestorePreviousFlashScreen(true);
        } else {
            RestorePreviousFlashScreen(true);
        }
        break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyMorphHeadScreen(eCASMenuButtons button)
{
    if (button == BUTTON_BACK) {
        field_0xb8->mSimRenderer->mModel->GetSimModelPart(Character::BODY_PART_FIRST)->SetModelFlag(1, true);
        field_0xb8->PostEvent(CasEventSetMorphRegion(8));
        field_0xb8->PostEvent(CasEventResetCharacter(mSimStates[0]->GetSimDescription()->GetSpecies()));
        BroadcastNewFocus();
        RestorePreviousFlashScreen(true);
    } else {
        field_0xb8->PostEvent(CasEventStoreCharacter());
        field_0xb8->PostEvent(CasEventSetMorphRegion(8));
        RestorePreviousFlashScreen(true);
    }
}

void CASTargetTSC6::OnButtonSelect_FashionHeadScreen(eCASMenuButtons button)
{
    if (mMediator->GetCasMode() == 1 || mMediator->GetCasMode() == 9) {
        switch (button) {
        case 0:
        case 1:
        case 2:
        case 3:
            OverlayGridScreenHideCurrentScreen();
            break;
        case 4:
            if (mSimStates[0]->GetSimDescription()->GetFlag(0))
                OverlayGridScreenHideCurrentScreen();
            else
                RestorePreviousFlashScreen(true);
            break;
        case BUTTON_BACK:
        case 5:
        default:
            RestorePreviousFlashScreen(true);
            break;
        }
    } else {
        switch (button) {
        case 0:
        case 1:
        case 2:
            OverlayGridScreenHideCurrentScreen();
            break;
        case 3:
            if (mSimStates[0]->GetSimDescription()->GetFlag(0))
                OverlayGridScreenHideCurrentScreen();
            else
                RestorePreviousFlashScreen(true);
            break;
        case BUTTON_BACK:
        case 4:
        case 5:
        default:
            RestorePreviousFlashScreen(true);
            break;
        }
    }
}

// The highlighted button changed. On the face screen that also picks what the sliders move.
void CASTargetTSC6::OnButtonChange(const char *value)
{
    if (mFlags[10]) {
        int button = AtoI(value);
        if (mCurrentState.mScreenID == SCREEN_BODY_MORPH_HEAD) {
            switch ((u32)button) {
            case 0: {
                CasMediator *mediator = mMediator;
                mediator->PostEvent(CasEventSetMorphRegion(2));
                break;
            }
            case 1: {
                CasMediator *mediator = mMediator;
                mediator->PostEvent(CasEventSetMorphRegion(4));
                break;
            }
            case 2: {
                CasMediator *mediator = mMediator;
                mediator->PostEvent(CasEventSetMorphRegion(5));
                break;
            }
            case 3: {
                CasMediator *mediator = mMediator;
                mediator->PostEvent(CasEventSetMorphRegion(6));
                break;
            }
            case 4: {
                CasMediator *mediator = mMediator;
                mediator->PostEvent(CasEventSetMorphRegion(7));
                break;
            }
            }
        }
        mCurrentState.mScreen = button;
        BroadcastNewFocus();
    }
}

void CASTargetTSC6::SetVariable_CMU_Randomize(const char *value)
{
    if (mFlags[10] && mCurrentState.mScreenID == 0 && mMediator->GetEditSimDescription()) {
        SetHandleInput(false);
        UIAUDIO::Instance()->PlaySound(0x890d05f7);
        CasSimDescription *sim = mMediator->GetEditSimDescription();
        Character::eSpecies species = (Character::eSpecies)1;
        if (mFlags[16])
            species = (Character::eSpecies)0;
        sim->Randomize(species, true, false);
        CasMediator *mediator = mMediator;
        mediator->PostEvent(CasEventInitCharacter(*sim, true, 0, false));
    }
}

void CASTargetTSC6::SetVariable_CHT_Accept(const char *value)
{
    if (mFlags[10] && field_0x394) {
        UIAUDIO::Instance()->PlaySound(0x1d172bee);
        ChangeToSelectedArchetype();
    }
}

void CASTargetTSC6::OnButtonSelect_GenderScreen(eCASMenuButtons button)
{
    switch (button) {
    case 2:
        OverlayArchetypeScreen();
        break;
    case BUTTON_BACK:
    default:
        if (_globals.mEnableSimNpcEditing || _globals.mEnableCasIconEditing)
            SpawnYesNoDialog(1, _globals.GetNewUIString("cas_genetics_exit_prompt", 0), (const u16 *)"\0", 1, 0);
        else
            BackoutAndShutdown(false);
        break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyScreen(eCASMenuButtons button)
{
    switch (button) {
    case 2:
        OverlayNewFlashScreen(SCREEN_BODY_MORPH_BODY, 0);
        break;
    case 3:
        OverlayNewFlashScreen(SCREEN_BODY_MORPH_HEAD, 0);
        break;
    case 4:
        OverlayGridScreenHideCurrentScreen();
        break;
    case 0:
    case 1:
        break;
    case BUTTON_BACK:
    case 5:
    default:
        RestorePreviousFlashScreen(true);
        break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyMorphBodyScreen(eCASMenuButtons button)
{
    if (button == BUTTON_BACK) {
        field_0xb8->PostEvent(CasEventResetCharacter(mSimStates[0]->GetSimDescription()->GetSpecies()));
        RestorePreviousFlashScreen(true);
    } else {
        field_0xb8->PostEvent(CasEventStoreCharacter());
        RestorePreviousFlashScreen(true);
    }
}

void CASTargetTSC6::OnButtonSelect_FashionTopScreen(eCASMenuButtons button)
{
    if (button == 0)
        OverlayGridScreenHideCurrentScreen();
    else
        RestorePreviousFlashScreen(true);
}

void CASTargetTSC6::OnButtonSelect_FashionBottomScreen(eCASMenuButtons button)
{
    switch (button) {
    case 0:
    case 1:
        OverlayGridScreenHideCurrentScreen();
        break;
    default:
        RestorePreviousFlashScreen(true);
        break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionAccessoriesScreen(eCASMenuButtons button)
{
    switch (button) {
    case 0:
    case 1:
    case 2:
        OverlayGridScreenHideCurrentScreen();
        break;
    default:
        RestorePreviousFlashScreen(true);
        break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionScreen(eCASMenuButtons button)
{
    switch (button) {
    case 0:
        OverlayNewFlashScreen((eScreenName)7, 0);
        break;
    case 1:
        OverlayNewFlashScreen((eScreenName)8, 0);
        OnButtonSelect_FashionTopScreen((eCASMenuButtons)0);
        break;
    case 2:
        OverlayNewFlashScreen((eScreenName)9, 0);
        break;
    case 3:
        OverlayNewFlashScreen((eScreenName)10, 0);
        break;
    case 4:
        if (mMediator->GetCasMode() == 9)
            BackoutAndShutdown(true);
        else if (mMediator->GetCasMode() == 1)
            SpawnYesNoDialog(2, _globals.GetNewUIString("cas_genetics_exit_prompt", 0), (const u16 *)"", 1, 0);
        else
            RestorePreviousFlashScreen(true);
        break;
    case BUTTON_BACK:
    default:
        if (mMediator->GetCasMode() == 9)
            BackoutAndShutdown(false);
        else if (mMediator->GetCasMode() == 1)
            SpawnYesNoDialog(3, _globals.GetNewUIString("cas_genetics_exit_prompt", 0), (const u16 *)"", 1, 0);
        else
            RestorePreviousFlashScreen(true);
        break;
    }
}

// Backing out puts the Sim and the dyes back the way they were; "done" keeps the new design.
void CASTargetTSC6::OnButtonSelect_FashionDesignScreen(eCASMenuButtons button)
{
    if (button == BUTTON_BACK) {
        field_0xb8->PostEvent(CasEventResetCharacter(mSimStates[0]->GetSimDescription()->GetSpecies()));
        InventoryItems *inventory = CasUtils::GetCASInventory();
        if (inventory) {
            s16 held[10];
            inventory->GetDyesInInventory(held);
            for (s16 color = 1; color < 9; color++) {
                s16 count = held[color] - mDyeCounts[color];
                if (count > 0) {
                    inventory->RemoveTokenItemOutOfLine(inventory->GetDyeTokenID((Sim::eDyeColor)color), count);
                } else if (count < 0) {
                    inventory->AddTokenItem(inventory->GetDyeTokenID((Sim::eDyeColor)color), -count);
                }
            }
        }
        RestorePreviousFlashScreen(false);
        OverlayGridScreenHideCurrentScreen();
    } else if (mCurrentState.mButtons[button] == 7) {
        mMediator->PostEvent(CasEventStoreCharacter());
        RestorePreviousFlashScreen(true);
        if (mCurrentState.mScreenID == 8)
            RestorePreviousFlashScreen(true);
    }
}

#ifdef NON_MATCHING
// 2 of 114 words differ: the second event's category and vtable are stored in the other order.
// Tried: the mediator as a local and read in the call (6 words).
// Picks the sex. The costume's dataset for it is looked up and let go at once, which loads it.
void CASTargetTSC6::SetVariable_CMU_sexSet(const char *value)
{
    if (mFlags[10] && mCurrentState.mScreenID == 0) {
        SetHandleInput(false);
        EString costume = CasUtils::GetArchetypeCostumeName((Sim::eArchetype)0);
        EString name;
        if (strcmp("male", value) == 0) {
            name.Format("am_%s", costume.c_str());
            EResource *dataset = _datasetman.AddRef(name.c_str(), 0, 0);
            if (dataset)
                _datasetman.DelRef(dataset, 0);
            mFlags.setFlag(16, true);
            CasMediator *mediator = field_0xb8;
            mediator->PostEvent(CasEventResetCharacter((Character::eSpecies)0));
        } else {
            name.Format("af_%s", costume.c_str());
            EResource *dataset = _datasetman.AddRef(name.c_str(), 0, 0);
            if (dataset)
                _datasetman.DelRef(dataset, 0);
            mFlags.setFlag(16, false);
            CasMediator *mediator = field_0xb8;
            mediator->PostEvent(CasEventResetCharacter((Character::eSpecies)1));
        }
    }
}
#endif

#ifdef NON_MATCHING
// 0 of 126 words differ, but the two pointers to member functions in .rodata can be linked only
// with a `ptmf` line in rebuild/exceptions.txt, which is the owner's to add.
// The rebuild does not ask for one here: the callbacks are in another file, so it takes the
// pointers for text and compares one zero byte.
void CASTargetTSC6::SpawnOKDialog(const u16 *text, const u16 *title)
{
    SetHandleInput(false);
    ((UIDialog *)mDialog)->field_0x4 = 0;
    ((UIDialog *)mDialog)->field_0xc = 1;
    ((UIDialog *)mDialog)->mNumButtons = 1;
    ((UIDialog *)mDialog)->field_0x34 = _globals.GetNewUIString("ok", 0);
    ((UIDialog *)mDialog)->field_0x2c = text;
    ((UIDialog *)mDialog)->field_0x30 = title;
    ((UIDialog *)mDialog)->field_0x20 = 0;
    ((UIDialog *)mDialog)->mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &CASTargetTSC6::DialogOKSelectionCallback);
    ((UIDialog *)mDialog)->mZeroInputFunctor =
        makeFunctor((CBFunctor0 *)0, *this, &CASTargetTSC6::DialogNoSelectionCallback);
    ((UIDialog *)mDialog)->mClosedFunctor = makeFunctor((CBFunctor0 *)0, *(UIDialog *)mDialog, &UIDialog::DialogClosedCallback);
    ((UIDialog *)mDialog)->SpawnDialog();
}
#endif

// The grid's delete button: with a value, ask before deleting the highlighted clothing item
// (only one nobody wears); without one, close the grid and show the screen again.
void CASTargetTSC6::SetVariable_CGR_Delete(const char *value)
{
    if (!mFlags[10])
        return;
    if (AtoI(value)) {
        if (mGridTarget->GetHighlightedOption() == -1)
            return;
        s16 id = mGridTarget->GetHighlightedClothingItemInstanceID();
        InventoryItems *inventory = CasUtils::GetCASInventory();
        if (!inventory || !id)
            return;
        InventoryItem *item = inventory->GetItemByInstanceID(id);
        if (!item)
            return;
        ClothingItem *clothing = 0;
        if (item->IsClothing())
            clothing = (ClothingItem *)item;
        // Wii: IsWorn, the owner's neighbour ID.
        if (clothing && !clothing->field_0xc)
            SpawnYesNoDialog(5, _globals.GetNewUIString("cas_delete_clothing_item_prompt", 0), (const u16 *)"", 1, 0);
    } else {
        mFlags.setFlag(17, false);
        if (mGridTarget)
            delete mGridTarget;
        mGridTarget = 0;
        RefreshFlashUIScreen(mCurrentState);
    }
}

// Starts the screen: with `a` the mediator is somebody else's and no Sim is made. The first two
// modes begin with the default names and a woman; the pet screens take the edited Sim's kind.
void CASTargetTSC6::Init(bool a)
{
    if (!_gd.mCAFTarget) {
        PreloadGridIconShaders();
        PreloadIdleAnimations();
    }
    // Wii: ENeighborhoodCustomChar::GetGUID.
    Globs::pNeighborhood->GetSimCache()->ClearOneSimFromCache(_gd.mCustomChars[mSlot].field_0x20[1]);
    field_0xb8 = new CasMediator;
    StartupMediator(a);
    Globs::pSound->SetGameMode(4);
    Globs::pSound->ResumeSounds();
    if (!a && (_globals.mEnableSimNpcEditing || _globals.mEnableCasIconEditing))
        mNpcEditor = new CasNpcEditor;
    if (mNpcEditor) {
        field_0xb8->AddListener(mNpcEditor);
        if (_globals.mEnableSimNpcEditing)
            mNpcEditor->Enable(CasNpcEditor::EDIT_NPC);
        else if (_globals.mEnableCasIconEditing)
            mNpcEditor->Enable(CasNpcEditor::EDIT_ICON);
    }
    UIDB::UIDBSetInt("MEM_source", 2);
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        mSimStates[i] = 0;
        mRenderers[i] = 0;
    }
    mSlot = 0;
    GetFamilyName().erase();
    SetHasCharacterInSlot(mSlot, false);
    ChangeMediator(mSlot, 0);
    if (field_0xb8->GetCasMode() == 0 || field_0xb8->GetCasMode() == 7) {
        UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", 0));
        UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", 0));
        UIDB::UIDBSetInt("CAS_gender", SimModelTSC6::ConvertSpeciesToGenderIndex(Character::SPECIES_1));
        if (!a)
            field_0xb8->PostEvent(CasEventInitCharacter(*field_0xb8->GetEditSimDescription(), false, 0, false));
    } else if (field_0xb8->GetCasMode() == 1 || field_0xb8->GetCasMode() == 9) {
        UIDB::UIDBSetInt("CAS_gender", SimModelTSC6::ConvertSpeciesToGenderIndex(
                                           GetMediator()->GetEditSimDescription()->GetSpecies()));
        InitializeToScreen(mCurrentState, SCREEN_PET_MAIN);
    }
    if (!a)
        mFlags.setFlag(8, true);
    mFlags.setFlag(15, true);
}

// Makes another slot the one being edited. A state given is another screen's Sim, which the slot
// takes a copy of; otherwise an empty slot gets its state and renderer.
void CASTargetTSC6::ChangeMediator(int slot, CasSimState *state)
{
    if (!mFlags[6])
        return;
    if (state) {
        field_0xb8->PostEvent(CasEventInitCharacter(*state->GetSimDescription(), false, 0, false));
        mRenderers[slot]->SetPositionNum(slot);
        mRenderers[slot]->SetMediator(field_0xb8);
        SetHasCharacterInSlot(slot, true);
        CasSimDescription *sim = field_0xb8->GetEditSimDescription();
        UIDB::UIDBSetString("Player1FirstName", sim->firstName);
        if (slot == mSlot && mFlags[7])
            return;
    } else if (!mSimStates[slot] && !mRenderers[slot]) {
        mSimStates[slot] = new CasSimState;
        mRenderers[slot] = new CasSimRenderer(0, false);
        mRenderers[slot]->SetPositionNum(slot);
        mRenderers[slot]->SetMediator(field_0xb8);
    } else if (slot == mSlot && mFlags[7]) {
        return;
    }
    if (mFlags[7]) {
        field_0xb8->RemoveListener(mRenderers[mSlot]);
        field_0xb8->RemoveListener(mSimStates[mSlot]);
    }
    field_0xb8->AddListener(mSimStates[slot]);
    field_0xb8->AddListener(mRenderers[slot]);
    field_0xb8->SetSimState(mSimStates[slot]);
    field_0xb8->SetSimRenderer(mRenderers[slot]);
    mRenderers[mSlot]->SetMediator(field_0xb8);
    mRenderers[slot]->SetMediator(field_0xb8);
    switch (field_0xb8->GetCasMode()) {
    case 0:
    case 7:
        SetHasCharacterInSlot(slot, true);
        break;
    case 1: {
        // The Sim whose neighbour ID the movie left.
        int found = 0;
        int id = UIDB::UIDBGetInt("CAS_neighborID");
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if ((int)_gd.mCustomChars[i].field_0x20[2] == id) {
                found = i;
                break;
            }
        }
        field_0xb8->PostEvent(
            CasEventInitCharacter(*_gd.mCustomChars[found].GetCustomSimDescription(), false, 0, false));
        SetHasCharacterInSlot(slot, true);
        break;
    }
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 8:
    case 9:
        break;
    }
    mSlot = slot;
    mFlags.setFlag(7, true);
    field_0xb8->PostEvent(CasEventStoreCharacter());
}
