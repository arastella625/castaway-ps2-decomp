#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "game/ui/targets/cas/CASTargetTSC6Inline.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EShaderManager.h"
#include "game/level/EResource.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasNpcEditor.h"
#include "game/cas/CasScene.h"
#include "game/cas/CasSceneDefault.h"
#include "game/cas/CasSceneInGame.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "base/core/ewcs.h"
#include "game/cas/LatticeParam.h"
#include "game/cas/ReleaseMacros.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/cas/CAFTarget.h"
#include "game/ui/targets/cas/CASArchetypeTarget.h"
#include "game/ui/targets/cas/CASGridTarget.h"
#include "game/ui/targets/cas/CASPersonalTarget.h"
#include "game/ui/targets/s2c/K2YTarget.h"

inline CasEventChangeFocus::~CasEventChangeFocus()
{
}

inline void CASTargetTSC6::RefreshFlashUIScreenInline(CASUIScreenState state)
{
    char screen[0x10];
    Sprintf(screen, "%d", state.mScreen);
    const char *const args[] = { state.mScreenName, screen };
    AptViewer_CallFunction("cmuRefresh", 0, 0, 2, args);
}

void CASTargetTSC6::InitializeToScreen(CASUIScreenState &state, eScreenName screen)
{
    state.mScreenID = screen;
    state.mScreen = 0;
    state.field_0x0 = BuildButtonString(screen, state.mScreenName, (eCASMenuButtons *)state.mButtons);
}

// Opens a screen that is drawn over the current one: only the buttons go away.
void CASTargetTSC6::OverlayNewFlashScreenHidePrevious(eScreenName screen, u32 selected)
{
    CASUIScreenState state;
    state.mScreen = selected;
    state.mScreenID = screen;
    state.field_0x0 = BuildButtonString(screen, state.mScreenName, (eCASMenuButtons *)state.mButtons);
    mPreviousStates.push_back(mCurrentState);
    mCurrentState = state;
    HideFlashUIScreen();
}

// The same for a screen that replaces what the Flash movie shows.
void CASTargetTSC6::OverlayNewFlashScreen(eScreenName screen, u32 selected)
{
    CASUIScreenState state;
    for (int i = 0; i < 7; i++)
        mCurrentChoice[i] = 1;
    state.mScreen = selected;
    state.mScreenID = screen;
    state.field_0x0 = BuildButtonString(screen, state.mScreenName, (eCASMenuButtons *)state.mButtons);
    mPreviousStates.push_back(mCurrentState);
    mCurrentState = state;
    RefreshFlashUIScreenInline(mCurrentState);
}

void CASTargetTSC6::RestorePreviousFlashScreen(bool refresh)
{
    if (!mPreviousStates.empty()) {
        mCurrentState = LastState(mPreviousStates);
        mPreviousStates.pop_back();
        if (refresh)
            RefreshFlashUIScreenInline(mCurrentState);
    }
}

void CASTargetTSC6::OverlayGridScreenHideCurrentScreen()
{
    HideFlashUIScreen();
    mFlags.setFlag(17, true);
    mGridTarget = new CASGridTarget(*field_0xb8);
}

void CASTargetTSC6::OverlayPersonalScreen(bool a)
{
    HideFlashUIScreen();
    mPersonalTarget = new CASPersonalTarget(*field_0xb8, a);
}

// The face or body region a button of the two morph screens stands for; 8 is none.
int CASTargetTSC6::ConvertIndexToMorphRegion(eScreenName screen, u32 index)
{
    switch (screen) {
    case SCREEN_BODY_MORPH_BODY:
        switch ((int)index) {
        case 0:
            return 0;
        case 1:
            return 1;
        case 2:
            return 3;
        }
        break;
    case SCREEN_BODY_MORPH_HEAD:
        switch (index) {
        case 0:
            return 2;
        case 1:
            return 4;
        case 2:
            return 5;
        case 3:
            return 6;
        case 4:
            return 7;
        }
        break;
    }
    return 8;
}

Character::eBodyPart CASTargetTSC6::ConvertPartUIFocusToBodyPart(int focus)
{
    return ConvertPartUIFocusToBodyPartInline(focus);
}

void CASTargetTSC6::LaunchKeyboard()
{
    K2YTarget::KeyboardWorkOrder orders[2];
    orders[0].Initialize("k2y_enter_first_name", UIDB::UIDBGetString("Player1FirstName"),
                         (u16 *)UIDB::UIDBGetString("Player1FirstName"));
    orders[1].Initialize("k2y_enter_last_name", UIDB::UIDBGetString("FamilyName"),
                         (u16 *)UIDB::UIDBGetString("Player1LastName"));
    delete mKeyboard;
    mKeyboard = 0;
    mKeyboard = new K2YTarget;
    field_0xb8->AddListener(mKeyboard);
    mKeyboard->StartUp(orders, 2, (K2YTarget::K2Y_INPUT_MAXIMUM)0);
    mKeyboard->SetRouterCompletionString("K2Y_done");
}

void CASTargetTSC6::RemoveKeyboard()
{
    if (mKeyboard) {
        if (field_0xb8)
            field_0xb8->RemoveListener(mKeyboard);
        delete mKeyboard;
    }
    mKeyboard = 0;
}

CasScene *CASTargetTSC6::CreateScene(const int mode)
{
    CasScene *scene;
    switch (mode) {
    case 0:
    case 6:
    case 7:
    case 8:
    case 9:
        scene = new CasSceneDefault;
        break;
    case 1:
        scene = new CasSceneInGame;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    default:
        return 0;
    }
    if (scene)
        scene->Init();
    return scene;
}

void CASTargetTSC6::BroadcastNewFocus()
{
    int focus = GetCurrentUIFocus(mCurrentState);
    if (focus) {
        field_0xb8->PostEvent(
            CasEventChangeFocus(ConvertUIFocusToEventFocus(focus), focus, field_0xa0, field_0xa4));
    }
}

void CASTargetTSC6::GobackAndRestore()
{
    RefreshCurrentScreen();
    SetHandleInput(true);
}

// True once the screen is on its way out, or there was none.
bool CASTargetTSC6::UnloadLastScreen()
{
    UIScreenManager *manager = _globals.mScreenManager;
    bool unloaded = false;
    if (mScreen == UISCREEN_NONE) {
        unloaded = true;
    } else if (!manager->IsUIScreenUnloaded(mScreen) && !manager->IsUIScreenMarkedForUnloading(mScreen)) {
        manager->UnloadUIScreen(mScreen);
        unloaded = true;
        mUnloadingScreen = mScreen;
        mScreen = UISCREEN_NONE;
    }
    return unloaded;
}

void CASTargetTSC6::GotoGame()
{
    SaveCASDataToNeighborhood();
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x21);
    SetHandleInput(false);
}

void CASTargetTSC6::Shutdown()
{
    if (!mFlags[12]) {
        mShutdownStep = 0;
        mFlags.setFlag(12, true);
        if (mButtonFilter) {
            popAptButtonFilter(mButtonFilter);
            mButtonFilter = 0;
        }
        if (_gd.field_0x48)
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::FROM_CAS);
        if (mMediator->GetCasMode() == 1)
            _gd.mG2DShown = false;
    }
}

void CASTargetTSC6::DialogOKSelectionCallback(int selection)
{
    SetHandleInput(true);
    mDialog.HideDialog();
}

// The dialog's "no" does nothing here; SpawnOKDialog passes it as the functor.
void CASTargetTSC6::DialogNoSelectionCallback()
{
}

// Beside its callbacks: from another file the rebuild doesn't see the pointers to them as such
// (rebuild/README.md, "Exceptions").
void CASTargetTSC6::SpawnOKDialog(const u16 *text, const u16 *title)
{
    SetHandleInput(false);
    mDialog.field_0x4 = 0;
    mDialog.field_0xc = 1;
    mDialog.mNumButtons = 1;
    mDialog.field_0x34 = _globals.GetNewUIString("ok", 0);
    mDialog.field_0x2c = text;
    mDialog.field_0x30 = title;
    mDialog.field_0x20 = 0;
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &CASTargetTSC6::DialogOKSelectionCallback);
    mDialog.mZeroInputFunctor =
        makeFunctor((CBFunctor0 *)0, *this, &CASTargetTSC6::DialogNoSelectionCallback);
    mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::DialogClosedCallback);
    mDialog.SpawnDialog();
}

void CASTargetTSC6::PreloadGridIconShaders()
{
    for (int i = 0; i < GRID_SHADER_COUNT; i++)
        s_pGridIconShaders[i] = _shaderman.AddRef(kGRID_SHADERS_IDS[i], 0, 0);
}

void CASTargetTSC6::UnloadGridIconShaders()
{
    for (int i = 0; i < GRID_SHADER_COUNT; i++)
        RELEASE_RESOURCE(s_pGridIconShaders[i]);
}

void CASTargetTSC6::PreloadIdleAnimations()
{
    UnloadIdleAnimations();
    u32 count = CasSimRenderer::GetNumAnimationsPerGender();
    s_pIdleAnimations = new EResource *[count * 2];
    for (u32 i = 0; i < count; i++)
        s_pIdleAnimations[i] = _animman.AddRef(CasSimRenderer::s_nCasFemaleSimAnimations[i], 0, 0);
    for (u32 i = 0; i < count; i++)
        s_pIdleAnimations[count + i] = _animman.AddRef(CasSimRenderer::s_nCasMaleSimAnimations[i], 0, 0);
    s_pIdleCharacter = _characterman.AddRef(0x1fb80af4, 0, 0);
}

#ifdef NON_MATCHING
// 12 of 52 words differ: s2 and s3 are swapped between the count and the array's address. Tried:
// a plain if, the macro, the doubling in the loop condition, a separate total and a while loop.
void CASTargetTSC6::UnloadIdleAnimations()
{
    if (s_pIdleAnimations) {
        u32 count = CasSimRenderer::GetNumAnimationsPerGender() * 2;
        for (u32 i = 0; i < count; i++) {
            RELEASE_RESOURCE(s_pIdleAnimations[i]);
        }
        DELETE_ARRAY(s_pIdleAnimations);
        RELEASE_RESOURCE(s_pIdleCharacter);
    }
}
#endif

// Leaves Create-a-Sim, keeping the Sim or not. Inside Create-a-Family the family screen goes on.
void CASTargetTSC6::BackoutAndShutdown(bool keep)
{
    HideFlashUIScreen();
    if (_gd.mCAFTarget) {
        mFlags.setFlag(13, true);
        mFlags.setFlag(14, keep);
        SetHandleInput(false);
    } else if (keep) {
        GotoGame();
    } else {
        if (mMediator->GetCasMode() == 1)
            SaveCASDataToNeighborhood();
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)2);
    }
}

void CASTargetTSC6::Update()
{
    if (mFlags[15]) {
        if (mGridTarget)
            mGridTarget->Update();
        if (field_0x394)
            field_0x394->Update();
        if (mScene) {
            mScene->Update(_dt);
            if (field_0xb8->GetCasMode() == 3) {
                for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
                    if (mRenderers[i])
                        mRenderers[i]->Update(_dt);
                }
            } else {
                mRenderers[mSlot]->Update(_dt);
            }
            if (mNpcEditor)
                mNpcEditor->Update(_dt);
        }
    }
}

void CASTargetTSC6::Draw(ERC *rc)
{
    if (mScene) {
        mScene->Draw(rc);
        mRenderers[mSlot]->Draw(rc);
        if (mNpcEditor) {
            mNpcEditor->Draw(rc);
            if (mFlags[mSlot % 6] && mRenderers[mSlot]->mFlags[3])
                mRenderers[mSlot]->DrawFaceImage(rc);
        }
    }
}

// Asked every frame until it says yes: the first time it lets everything go, then it waits for
// the Flash screen to be unloaded.
bool CASTargetTSC6::IsShutdown()
{
    bool done = false;
    if (_gd.mCAFTarget || LoadingScreenStateMachine::IsFadedIn()) {
        if (mShutdownStep == 0) {
            mShutdownStep = 1;
            ShutdownMediator();
            DELETE_OBJECT(mKeyboard);
            RELEASE_INTERFACE(mScene);
            UnloadLastScreen();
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

void CASTargetTSC6::StartupMediator(bool keepScene)
{
    if (!mFlags[6]) {
        field_0xb8->SetCasMode(UIDB::UIDBGetInt("CAS_mode"));
        if (!keepScene) {
            if (_gd.mCAFTarget)
                mScene = _gd.mCAFTarget->GetScene();
            else
                mScene = CreateScene(field_0xb8->GetCasMode());
            if (mScene)
                mScene->AddRef();
            field_0xb8->SetScene(mScene);
            field_0xb8->AddListener(mScene);
        }
        field_0xb8->SetNavTarget(this);
        field_0xb8->AddListener(this);
        _globals.mCasMode = field_0xb8->GetCasMode();
        mButtonFilter = pushAptButtonFilterALL(mBankName);
        field_0xb8->SetControllerFilterId(mButtonFilter, 0);
        mFlags.setFlag(6, true);
    }
}

void CASTargetTSC6::ShutdownMediator()
{
    if (mFlags[6]) {
        if (mFlags[7]) {
            field_0xb8->RemoveListener(mRenderers[mSlot]);
            field_0xb8->RemoveListener(mSimStates[mSlot]);
        }
        field_0xb8->SetNavTarget(0);
        if (mKeyboard)
            field_0xb8->RemoveListener(mKeyboard);
        if (mNpcEditor)
            field_0xb8->RemoveListener(mNpcEditor);
        field_0xb8->RemoveListener(this);
        if (mScene) {
            field_0xb8->RemoveListener(mScene);
            if (_gd.mCAFTarget)
                mScene->SetMediator(_gd.mCAFTarget->mMediator);
        }
        mFlags.setFlag(7, false);
        mFlags.setFlag(6, false);
    }
}

// Which of CasEventChangeCharacter's changes a pad button makes on a button of the screens;
// false when it makes none.
bool CASTargetTSC6::ConvertPartUIFocusOptionToChangeEvent(int focus, int button, int &change)
{
    bool converted = true;
    switch (focus) {
    case 12:
    case 29:
        switch (button) {
        case 4:
            change = 16;
            break;
        case 6:
            change = 14;
            break;
        default:
            converted = false;
            break;
        }
        break;
    case 32:
        if (button == 4)
            change = 21;
        else
            converted = false;
        break;
    case 30:
        switch (button) {
        case 3:
            change = 28;
            break;
        case 5:
            change = 29;
            break;
        default:
            converted = false;
            break;
        }
        break;
    case 31:
        if (button == 4)
            change = 31;
        else
            converted = false;
        break;
    case 35:
        if (button == 5)
            change = 2;
        else
            converted = false;
        break;
    case 37:
        if (button == 5)
            change = 8;
        else
            converted = false;
        break;
    case 38:
        if (button == 5)
            change = 11;
        else
            converted = false;
        break;
    case 40:
        switch (button) {
        case 5:
            change = 34;
            break;
        case 3:
            change = 33;
            break;
        default:
            converted = false;
            break;
        }
        break;
    case 41:
        if (button == 5)
            change = 38;
        else
            converted = false;
        break;
    case 42:
        if (button == 5)
            change = 36;
        else
            converted = false;
        break;
    default:
        converted = false;
        break;
    }
    return converted;
}

// "CMU_iniMorph" and the button's number: where that slider starts.
f32 CASTargetTSC6::GetVariable_CMU_iniMorph(const char *name)
{
    CasSimDescription *sim = mMediator->GetEditSimDescription();
    if (!sim)
        return 0.0f;
    char number[3];
    number[0] = name[13];
    number[1] = name[14];
    number[2] = 0;
    f32 scale = 0.0f;
    int region = ConvertIndexToMorphRegion((eScreenName)mCurrentState.mScreenID, AtoI(number));
    Character::eSpecies species = sim->GetSpecies();
    switch (region) {
    case 0:
    case 1:
    case 2:
    case 3: {
        Sim::eLatticeMorphRegion lattice = LatticeParam::Instance()->ConvertEventRegionToLatticeParamRegion(
            (CasEventMorphCharacter::eMorphRegion)region);
        scale = LatticeParam::Instance()->ConvertMorphValToScale(sim->GetLatticeMorphValue(lattice), species, lattice);
        break;
    }
    case 4:
    case 5:
    case 6:
    case 7: {
        Sim::eMorphTargetRegion target = MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(
            (CasEventMorphCharacter::eMorphRegion)region);
        scale = MorphTargetParam::Instance()->ConvertMorphValToScale(sim->GetMorphTargetValue(target), species, target);
        break;
    }
    }
    return scale;
}

// Emitted here so the event built below is destroyed inline, as in the game.
inline CasEventMorphCharacter::~CasEventMorphCharacter() {}

// "CMU_morphVal" and the button's number: a slider moved to value (0 to 100). Posts the region's
// new morph value when it differs from the last one posted. Wii: SetVariable_CMU_morphVal.
void CASTargetTSC6::SetVariable_CMU_morphVal(const char *name, const char *value)
{
    if (!mFlags[10])
        return;
    char number[3];
    number[0] = name[13];
    number[1] = name[14];
    number[2] = 0;
    Character::eSpecies species = (Character::eSpecies)0;
    int region = ConvertIndexToMorphRegion((eScreenName)mCurrentState.mScreenID, AtoI(number));
    CasSimDescription *sim = mMediator->GetEditSimDescription();
    if (sim)
        species = sim->GetSpecies();
    f32 morph = 0.0f;
    f32 scale;
    if (AtoF(value) * 0.01f >= 0.0f) {
        if (AtoF(value) * 0.01f <= 1.0f)
            scale = AtoF(value) * 0.01f;
        else
            scale = 1.0f;
    } else {
        scale = 0.0f;
    }
    switch (region) {
    case 4:
    case 5:
    case 6:
    case 7: {
        Sim::eMorphTargetRegion target = MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(
            (CasEventMorphCharacter::eMorphRegion)region);
        morph = MorphTargetParam::Instance()->ConvertScaleToMorphVal(scale, species, target);
        break;
    }
    case 0:
    case 1:
    case 2:
    case 3: {
        Sim::eLatticeMorphRegion lattice = LatticeParam::Instance()->ConvertEventRegionToLatticeParamRegion(
            (CasEventMorphCharacter::eMorphRegion)region);
        morph = LatticeParam::Instance()->ConvertScaleToMorphVal(scale, species, lattice);
        break;
    }
    }
    if (mLastMorphRegion != region || mLastMorphScale != morph) {
        GetMediator()->PostEvent(CasEventMorphCharacter((CasEventMorphCharacter::eMorphRegion)region, morph));
        mLastMorphRegion = region;
        mLastMorphScale = morph;
    }
}

// The first screen: its title and the gender, randomize, customize and exit buttons.
void CASTargetTSC6::GetLocalizable_GenderScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title", 0));
        Install2DObject("CMU_titleIcon", 0xEB9B1864, 0);
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_personal_gender", 0));
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_sim_randomize", 0));
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_sim_customize", 0));
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_exit", 0));
    }
}

// The main menu: body, fashion, personality and name, then accept. Mode 8 (editing a Sim
// already in the family) has its own title.
void CASTargetTSC6::GetLocalizable_MainScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        if (mMediator->GetCasMode() == 8)
            ewcscpy(text, _globals.GetNewUIString("cas_main_edit", 0));
        else
            ewcscpy(text, _globals.GetNewUIString("cas_main", 0));
        Install2DObject("CMU_titleIcon", 0xEB9B1864, 0);
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body", 0));
        Install2DObject("CMU_buttonIcon00", 0xED3DE606, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_fashion", 0));
        Install2DObject("CMU_buttonIcon01", 0xC66E0A2F, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_personality", 0));
        Install2DObject("CMU_buttonIcon02", 0x6CCC0246, 0);
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_name", 0));
        Install2DObject("CMU_buttonIcon03", 0x68B693B2, 0);
    } else if (strcmp("CMU_button_04", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("Accept", 0));
    }
}

// Skin colour and body type show as "n/count" beside their buttons (5 skins, 2 bodies).
void CASTargetTSC6::GetLocalizable_BodyScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        if (mGridTarget) {
            mGridTarget->SubGetLocalizable(name, text, 0x1000);
        } else {
            ewcscpy(text, _globals.GetNewUIString("cas_body", 0));
            Install2DObject("CMU_titleIcon", 0x84ECE4AA, 0);
        }
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_personal_skin", 0));
    } else if (strcmp("CMU_arrNum_00", name) == 0) {
        char count[12];
        CasSimDescription *description = mSimStates[0]->GetSimDescription();
        if (description)
            Sprintf(count, "%d/%d", description->GetSkinColor() + 1, 5);
        else
            Sprintf(count, "1/1");
        UTF8ToUCS2(count, strlen(count) + 1, text);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_select_body", 0));
    } else if (strcmp("CMU_arrNum_01", name) == 0) {
        char count[12];
        CasSimDescription *description = mSimStates[0]->GetSimDescription();
        if (description)
            Sprintf(count, "%d/%d", description->GetBodyType() + 1, 2);
        else
            Sprintf(count, "1/1");
        UTF8ToUCS2(count, strlen(count) + 1, text);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_bodymorph", 0));
        Install2DObject("CMU_buttonIcon02", 0x2802DCBD, 0);
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_headmorph", 0));
        Install2DObject("CMU_buttonIcon03", 0x824F83BB, 0);
    } else if (strcmp("CMU_button_04", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_hair", 0));
        Install2DObject("CMU_buttonIcon04", 0xAA628CAD, 0);
    } else if (strcmp("CMU_button_05", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

// BUG: buttons 02 and 03 install each other's icon names, and 02 installs before its text.
void CASTargetTSC6::GetLocalizable_BodyMorphHeadScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_headmorph", 0));
        Install2DObject("CMU_titleIcon", 0x824F83BB, 0);
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_head", 0));
        Install2DObject("CMU_buttonIcon00", 0x91661B28, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_eyes", 0));
        Install2DObject("CMU_buttonIcon01", 0x918FD922, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        Install2DObject("CMU_buttonIcon03", 0x69919E27, 0);
        ewcscpy(text, _globals.GetNewUIString("cas_head_nose", 0));
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_mouth", 0));
        Install2DObject("CMU_buttonIcon02", 0xB6698167, 0);
    } else if (strcmp("CMU_button_04", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_jaw", 0));
        Install2DObject("CMU_buttonIcon04", 0xA32D4B6F, 0);
    } else if (strcmp("CMU_button_05", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

void CASTargetTSC6::GetLocalizable_BodyMorphBodyScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_bodymorph", 0));
        Install2DObject("CMU_titleIcon", 0x2802DCBD, 0);
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_torso", 0));
        Install2DObject("CMU_buttonIcon00", 0x8C7D2B0B, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_arms", 0));
        Install2DObject("CMU_buttonIcon01", 0x1F5E1127, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_legs", 0));
        Install2DObject("CMU_buttonIcon02", 0x0EB29485, 0);
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

// The last button goes back to the game in mode 1 (editing from the game), else finishes.
void CASTargetTSC6::GetLocalizable_FashionScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_fashion", 0));
        Install2DObject("CMU_titleIcon", 0xA4CB93C7, 0);
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_head_head", 0));
        Install2DObject("CMU_buttonIcon00", 0x3F86A560, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_tops", 0));
        Install2DObject("CMU_buttonIcon01", 0xF35C8D23, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_bottoms", 0));
        Install2DObject("CMU_buttonIcon02", 0xF1397628, 0);
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_title_accessories", 0));
        Install2DObject("CMU_buttonIcon03", 0xAC09B4A8, 0);
    } else if (strcmp("CMU_button_04", name) == 0) {
        switch (mMediator->GetCasMode()) {
        case 1:
            ewcscpy(text, _globals.GetNewUIString("cas_return_to_game", 0));
            break;
        case 0:
        default:
            ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
            break;
        }
    }
}

// Flag 0 of the first Sim's description chooses between "pants" and "pants and skirts".
void CASTargetTSC6::GetLocalizable_FashionBottomScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        if (mGridTarget) {
            mGridTarget->SubGetLocalizable(name, text, 0x1000);
        } else {
            ewcscpy(text, _globals.GetNewUIString("cas_title_bottoms", 0));
            Install2DObject("CMU_titleIcon", 0xF1397628, 0);
        }
    } else if (strcmp("CMU_button_00", name) == 0) {
        if (mSimStates[0]->GetSimDescription()->GetFlag(0))
            ewcscpy(text, _globals.GetNewUIString("cas_body_pants", 0));
        else
            ewcscpy(text, _globals.GetNewUIString("cas_body_pants_skirts", 0));
        Install2DObject("CMU_buttonIcon00", 0xF1397628, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_shoes", 0));
        Install2DObject("CMU_buttonIcon01", 0xE39B4327, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

void CASTargetTSC6::GetLocalizable_FashionAccessoriesScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        if (mGridTarget) {
            mGridTarget->SubGetLocalizable(name, text, 0x1000);
        } else {
            ewcscpy(text, _globals.GetNewUIString("cas_title_accessories", 0));
            Install2DObject("CMU_titleIcon", 0xAC09B4A8, 0);
        }
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_acc_arm", 0));
        Install2DObject("CMU_buttonIcon00", 0x11769DAE, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_acc_waist", 0));
        Install2DObject("CMU_buttonIcon01", 0x84CD099E, 0);
    } else if (strcmp("CMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_body_jewelry", 0));
        Install2DObject("CMU_buttonIcon02", 0xAC09B4A8, 0);
    } else if (strcmp("CMU_button_03", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

void CASTargetTSC6::GetLocalizable_FashionTopScreen(const char *name, u16 *text)
{
    if (strcmp("CMU_title", name) == 0) {
        if (mGridTarget) {
            mGridTarget->SubGetLocalizable(name, text, 0x1000);
        } else {
            ewcscpy(text, _globals.GetNewUIString("cas_title_torso", 0));
            Install2DObject("CMU_titleIcon", 0xF35C8D23, 0);
        }
    } else if (strcmp("CMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_tops_under", 0));
        Install2DObject("CMU_buttonIcon00", 0xF35C8D23, 0);
    } else if (strcmp("CMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
    }
}

// Wii: the same; each screen fills in its own strings.
int CASTargetTSC6::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    switch ((u32)mCurrentState.mScreenID) {
    case 0:
        GetLocalizable_GenderScreen(name, text);
        break;
    case 1:
        GetLocalizable_MainScreen(name, text);
        break;
    case 2:
        GetLocalizable_BodyScreen(name, text);
        break;
    case 3:
        GetLocalizable_BodyMorphBodyScreen(name, text);
        break;
    case 4:
        GetLocalizable_BodyMorphHeadScreen(name, text);
        break;
    case 6:
        GetLocalizable_FashionScreen(name, text);
        break;
    case 7:
        GetLocalizable_FashionHeadScreen(name, text);
        break;
    case 8:
        GetLocalizable_FashionTopScreen(name, text);
        break;
    case 9:
        GetLocalizable_FashionBottomScreen(name, text);
        break;
    case 10:
        GetLocalizable_FashionAccessoriesScreen(name, text);
        break;
    case 11:
        GetLocalizable_FashionDesignScreen(name, text);
        break;
    case 15:
        break;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// CAFTarget::SaveCASDataToNeighborhood's twin, for Create-a-Sim opened by itself. In the family
// modes (3 and 10) each filled slot's Sim is saved and the family named; otherwise only slot 0
// is saved. "MEM_source" 5 skips all of it.
bool CASTargetTSC6::SaveCASDataToNeighborhood()
{
    bool result = true;
    if (UIDB::UIDBGetInt("MEM_source") != 5) {
        if (field_0xb8->GetCasMode() == 3 || field_0xb8->GetCasMode() == 10) {
            int first = NghResFile::GetNumSimsPerFamily();
            for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
                if (HasCharacterInSlot(i)) {
                    if (i < first)
                        first = i;
                    SaveSimToFamilySlot(i);
                } else {
                    _gd.mCustomChars[i].mInSlot = 0;
                }
            }
            if (first < (int)NghResFile::GetNumSimsPerFamily()) {
                StringBuffer2 *name = *(StringBuffer2 **)&_gd.mCustomChars[6];
                if (name) {
                    if (GetFamilyName().length() > 0)
                        name->copy(GetFamilyName());
                    else
                        name->copy(_gd.mCustomChars[first].GetCustomSimDescription()->lastName);
                }
                if (_gd.SaveCreateAFamily(false, 0))
                    GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
            } else {
                result = false;
            }
        } else {
            SaveSimToFamilySlot(0);
            GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
        }
    }
    return result;
}

// Every button of every screen has a number of its own, which the camera and the grid go by. A
// button the screen doesn't have falls into the next screen's numbers, as in the original.
int CASTargetTSC6::GetCurrentUIFocus(CASUIScreenState state) const
{
    switch (state.mScreenID) {
    case 1:
        switch (state.mScreen) {
        case 0:
            return 2;
        case 1:
            return 3;
        case 2:
            return 5;
        case 3:
            return 6;
        case 4:
            return 7;
        }
    case 2:
        switch (state.mScreen) {
        case 0:
            return 8;
        case 1:
            return 9;
        case 2:
            return 10;
        case 3:
            return 11;
        case 4:
            return 12;
        case 5:
            return 13;
        }
    case 3:
        switch (state.mScreen) {
        case 0:
            return 14;
        case 1:
            return 15;
        case 2:
            return 16;
        case 3:
            return 17;
        }
    case 4:
        switch (state.mScreen) {
        case 0:
            return 18;
        case 1:
            return 19;
        case 2:
            return 21;
        case 3:
            return 20;
        case 4:
            return 22;
        case 5:
            return 23;
        }
    case 6:
        switch (state.mScreen) {
        case 0:
            return 24;
        case 1:
            return 25;
        case 2:
            return 26;
        case 3:
            return 27;
        case 4:
            return 28;
        }
    case 7:
        if (mMediator->GetCasMode() == 1 || mMediator->GetCasMode() == 9) {
            switch (state.mScreen) {
            case 0:
                return 29;
            case 1:
                return 30;
            case 2:
                return 31;
            case 3:
                return 33;
            case 4:
                if (mSimStates[0]->GetSimDescription()->GetFlag(0))
                    return 0x20;
                return 0x22;
            case 5:
                return 34;
            }
        } else {
            switch (state.mScreen) {
            case 0:
                return 30;
            case 1:
                return 31;
            case 2:
                return 33;
            case 3:
                if (mSimStates[0]->GetSimDescription()->GetFlag(0))
                    return 0x20;
                return 0x22;
            case 4:
                return 34;
            }
        }
        break;
    case 8:
        switch (state.mScreen) {
        case 0:
            return 35;
        case 1:
            return 36;
        }
    case 9:
        switch (state.mScreen) {
        case 0:
            return 37;
        case 1:
            return 38;
        case 2:
            return 39;
        }
    case 10:
        switch (state.mScreen) {
        case 0:
            return 40;
        case 1:
            return 41;
        case 2:
            return 42;
        case 3:
            return 43;
        }
        return 0;
    case 0:
    case 5:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        break;
    }
    return 0;
}
