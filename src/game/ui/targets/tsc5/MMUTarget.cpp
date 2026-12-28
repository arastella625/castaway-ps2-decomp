#include "game/ui/targets/tsc5/MMUTarget.h"
#include "game/simulator/core/SoundPlayer.h"
#include "engine/manager/EFontManager.h"
#include "game/ESimsApp.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/UIDB.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/NghResFile.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/GameData.h"
#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/UIQDTarget.h"
#include "base/core/ewcs.h"

// Wii: GetWidescreenOffset() in engine/graphics, the screen's horizontal offset; on PS2 it
// returns 0. Named from GetVariable's Wii body, which calls it at the same point.
int GetWidescreenOffset(); // 0x405C50
// Wii: g_ShowFreePlayLots, a bool there; the PS2 reads a word. Named from GetVariable's Wii body.
extern int g_ShowFreePlayLots; // 0x499AA0

// String arrays, not literals: strcpy from a short literal is expanded inline, and the game
// calls it.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sThree[] = "3";
static const u16 sEmpty[] = { 0 };
#include "game/ui/targets/tsc6/MMSTarget.h"
#include "game/ui/targets/s2c/CRDTarget.h"

extern "C" int strncmp(const char *a, const char *b, unsigned int count); // 0x47CBB0
int AtoI(const char *text);                                              // 0x3E0188, Wii's name
int Sscanf(const char *text, const char *format, ...);                    // 0x3D6C98, Wii's name

// Wii: NghFileNames, the neighbourhood files' names, 16 characters each.
extern char NghFileNames[][16]; // 0x4999A0

void MMUTarget::OnStartGameComplete(bool success)
{
    if (success) {
        LaunchSavedGame();
    } else {
        UIObjectBase::AptViewer_CallFunction("mmuShow", 0, 0, 0, 0);
        mSlideshow->UnpauseSlideshow();
    }
}

void MMUTarget::LaunchSavedGame()
{
    _globals.mTransitionType = 2;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x31);
}

// A member-function pointer to it sits beside "ps2_newgame_body" (0x4D09F0).
void MMUTarget::OnNewGameDialogClose(int selection)
{
    if (selection == 1)
        LaunchNewGame();
    else
        mSlideshow->UnpauseSlideshow();
}

int MMUTarget::ShouldShowNewGameDialog()
{
    return 1;
}

void MMUTarget::OnCancelKeyPressed(const char *name, const char *value)
{
}

void MMUTarget::OnSquareKeyPressed(const char *name, const char *value)
{
}

void MMUTarget::OnButtonChange(const char *value)
{
    int choice = AtoI(value);
    mPreviousChoice = mChoice;
    mChoice = choice;
    update_icons();
}

void MMUTarget::RemoveKeyboard()
{
    delete mKeyboard;
    mKeyboard = 0;
}

int MMUTarget::update_icons()
{
    if (mChoice < 0)
        return 0;
    return mChoice < 3;
}

void MMUTarget::Draw(ERC *rc)
{
}

u16 *MMUTarget::GetListItemName(const char *item)
{
    if (mListMode == 1)
        return GetNGHListItemName(item);
    if (mListMode == 2)
        return GetLotListItemName(item);
    return 0;
}

// "MMU_List_<n>" names neighbourhood file n; the result is a new Apt string.
u16 *MMUTarget::GetNGHListItemName(const char *item) const
{
    int index = 0;
    char name[0x100];
    Sscanf(item, "MMU_List_%d", &index);
    strcpy(name, NghFileNames[index]);
    u16 *wide = (u16 *)SimsAptMalloc(0x2000);
    UTF8ToUCS2(name, strlen(name) + 1, wide);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(wide) + 1) << 1);
    ewcscpy(result, wide);
    SimsAptFreeFunc(wide);
    return result;
}

// "MMU_List_<n>" names house n + 1; the result is a new Apt string, empty past the last house.
u16 *MMUTarget::GetLotListItemName(const char *item) const
{
    u32 index = 0;
    if (strncmp("MMU_List_", item, 9) == 0)
        index = AtoI(item + 9);
    if (index < NghResFile::GetNumHouses()) {
        const char *house = GetHouseNameText(index + 1);
        ELocString name = _globals.HouseNameText(house);
        const u16 *characters = name;
        u16 *result = (u16 *)SimsAptMalloc((ewcslen(characters) + 1) * 2);
        ewcscpy(result, characters);
        return result;
    }
    u16 *result = (u16 *)SimsAptMalloc(2);
    result[0] = 0;
    return result;
}

int MMUTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("MMU_exists", name) == 0) {
        mExists = 1;
        strcpy(result, sLoaded);
    } else if (strcmp("MMU_Is_Dev_Menu_Enabled", name) == 0) {
        strcpy(result, sZero);
    } else if (strcmp("MMU_Shorten_Lot_List", name) == 0) {
        if (_gd.IsAuthorMode() || g_ShowFreePlayLots)
            strcpy(result, sZero);
        else
            strcpy(result, sOne);
    } else if (strcmp("MMU_init_choices", name) == 0) {
        strcpy(result, sThree);
    } else if (strcmp("MMU_widescreen_offset", name) == 0) {
        Sprintf(result, "%d", -GetWidescreenOffset());
    }
    strlen(result);
    return (int)result;
}

int MMUTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("MMU_Development_Menu", name) == 0 || strcmp("MMU_Author_Mode", name) == 0) {
        ewcscpy(text, sEmpty);
    } else if (strncmp(name, "MMU_List", 8) == 0) {
        SimsAptFreeFunc(text);
        return (int)GetListItemName(name);
    } else if (strcmp("MMU_button_00", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("front_game_load", 0));
    } else if (strcmp("MMU_button_01", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("front_game_new", 0));
    } else if (strcmp("MMU_button_02", name) == 0) {
        ewcscpy(text, _globals.GetNewUIString("front_credits", 0));
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Wii's body less the Wii remote's grid offsets and rumble. MMU_RefreshCallback is still
// tested and does nothing.
void MMUTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("MMU_CANCEL_BUTTON", name) == 0) {
        OnCancelKeyPressed(name, value);
    } else if (strcmp("MMU_SQUARE_BUTTON", name) == 0) {
        OnSquareKeyPressed(name, value);
    } else if (strcmp("MMU_Choice", name) == 0) {
        OnButtonSelect(value);
    } else if (strcmp("MMU_Highlight", name) == 0) {
        OnButtonChange(value);
    } else if (strcmp("K2Y_done", name) == 0) {
        RemoveKeyboard();
        if (strcmp("next", value) == 0)
            LaunchNewGame();
        else
            AptViewer_CallFunction("mmuShow", 0, 0, 0, 0);
    } else if (strcmp("MMU_RefreshCallback", name) == 0) {
    } else if (varcmp(name, "CRD_Completed")) {
        AptViewer_CallFunction("mmuShow", 0, 0, 0, 0);
        delete mCredits;
        mCredits = 0;
        mSlideshow->UnpauseSlideshow();
    }
}

inline void MMUTarget::SetupCASInline()
{
    UIDB::UIDBSetInt("PlayerNumber", 0);
    UIDB::UIDBSetInt("CAS_mode", 0);
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", 0));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", 0));
}

void MMUTarget::SetupCAS()
{
    SetupCASInline();
}

// Button 0 loads a game, 1 shows the credits, 2 starts a new game.
void MMUTarget::OnButtonSelect(const char *value)
{
    switch (AtoI(value)) {
    case 1:
        mSlideshow->PauseSlideshow();
        AptViewer_CallFunction("mmuHide", 0, 0, 0, 0);
        mCredits = new CRDTarget(this);
        mCredits->ShowCredits();
        break;
    case 0:
        mSlideshow->PauseSlideshow();
        AptViewer_CallFunction("mmuHide", 0, 0, 0, 0);
        _gd.field_0x74 = 0;
        SetupCAS();
        UIDB::UIDBSetInt("MEM_source", 0);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x21);
        break;
    case 2:
        mSlideshow->PauseSlideshow();
        CreateNewGameDialog();
        break;
    }
}

void MMUTarget::LaunchNewGame()
{
    _gd.mAuthorMode = 0;
    if (_globals.field_0x4b8 == 0) {
        _gd.field_0x74 = 1;
        SetupCASInline();
        _globals.field_0x470 = 1;
    } else {
        _gd.field_0x74 = 0;
    }
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x31);
}

void MMUTarget::Update()
{
    UIAMBIENT::Instance()->UpdateAmbientSounds();
    if (_globals.field_0x4b8 == 1 && !StateMachineFlow::IsFlowRequestPending())
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x32);
}

MMUTarget::~MMUTarget()
{
    if (mCredits) {
        mCredits->HideCredits();
        delete mCredits;
        mCredits = 0;
    }
    delete mSlideshow;
    mSlideshow = 0;
    delete mKeyboard;
    mKeyboard = 0;
    if (!_globals.field_0x4b8)
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x29);
    UIObjectBaseClean();
}

MMUTarget::MMUTarget()
    : mExists(0), mListMode(0), field_0x90(0), field_0x94(0), field_0x98(0), mChoice(0), mPreviousChoice(0),
      mCredits(0), field_0x140(0), mKeyboard(0), mSlideshow(0)
{
    _globals.mTransitionType = 0;
    UI_OBJECT_FUNCTORS(MMUTarget);
    mBankName = "MMUTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallDraw((UIDrawTable::DrawTablePriority)0x19);
    InstallGetVariableCommand("MMU_exists");
    InstallGetVariableCommand("MMU_Is_Dev_Menu_Enabled");
    InstallGetVariableCommand("MMU_Shorten_Lot_List");
    InstallSetVariableCommand("MMU_CANCEL_BUTTON");
    InstallSetVariableCommand("MMU_SQUARE_BUTTON");
    InstallSetVariableCommand("MMU_RefreshCallback");
    InstallGetLocalizableCommand("MMU_Author_Mode");
    InstallGetLocalizableCommand("MMU_List_0");
    InstallGetLocalizableCommand("MMU_List_1");
    InstallGetLocalizableCommand("MMU_List_2");
    InstallGetLocalizableCommand("MMU_List_3");
    InstallGetLocalizableCommand("MMU_List_4");
    InstallGetLocalizableCommand("MMU_List_5");
    InstallGetLocalizableCommand("MMU_List_6");
    InstallGetLocalizableCommand("MMU_List_7");
    InstallGetLocalizableCommand("MMU_List_8");
    InstallGetLocalizableCommand("MMU_List_9");
    InstallGetLocalizableCommand("MMU_List_10");
    InstallGetLocalizableCommand("MMU_List_11");
    InstallGetLocalizableCommand("MMU_List_12");
    InstallGetLocalizableCommand("MMU_List_13");
    InstallGetLocalizableCommand("MMU_List_14");
    InstallGetLocalizableCommand("MMU_List_15");
    InstallGetLocalizableCommand("MMU_List_16");
    InstallGetLocalizableCommand("MMU_List_17");
    InstallGetLocalizableCommand("MMU_List_18");
    InstallGetLocalizableCommand("MMU_List_19");
    InstallGetLocalizableCommand("MMU_List_20");
    InstallGetLocalizableCommand("MMU_List_21");
    InstallGetLocalizableCommand("MMU_List_22");
    InstallGetLocalizableCommand("MMU_List_23");
    InstallGetLocalizableCommand("MMU_List_24");
    InstallGetLocalizableCommand("MMU_List_25");
    InstallGetLocalizableCommand("MMU_List_26");
    InstallGetLocalizableCommand("MMU_List_27");
    InstallSetVariableCommand("K2Y_done");
    InstallSetVariableCommand("MMU_SET_DEVMENU_STATE");
    InstallSetVariableCommand("MMU_NGH_INDEX");
    InstallSetVariableCommand("MMU_LOT_INDEX");
    InstallGetLocalizableCommand("MMU_button_00");
    InstallGetLocalizableCommand("MMU_button_01");
    InstallGetLocalizableCommand("MMU_button_02");
    InstallGetLocalizableCommand("MMU_button_03");
    InstallSetVariableCommand("MMU_Choice");
    InstallSetVariableCommand("MMU_Highlight");
    InstallGetVariableCommand("MMU_init_choices");
    InstallGetVariableCommand("MMU_widescreen_offset");
    Install2DObject("MMU_simsLogo", _gd.GetLocalizedSims2Logo(), 0);
    for (u32 i = 0; i < 3; i++)
        field_0x148[i] = (rand() & 1) ? true : false;
    update_icons();
    InstallAudio("MMU_SndShow", 0x9841CC2D);
    InstallAudio("MMU_SndHide", 0xA9FA57FC);
    InstallAudio("MMU_SndBoxEnter", 0xFF0225B4);
    InstallAudio("MMU_SndBrowse", 0x64AC15);
    InstallAudio("MMU_SndHit", 0x374BDCEA);
    InstallAudio("EEE_birdPeck", 0x3D79CA40);
    InstallAudio("EEE_birdFlap", 0xA1A686E);
    InstallAudio("EEE_gnomeStep", 0xED636793);
    InstallAudio("EEE_gnomeGiggle", 0x214E0968);
    InstallAudio("EEE_gnomeBlink", 0x4F91D1F5);
    if (GetSoundPlayer())
        GetSoundPlayer()->ResumeSounds();
    if (_globals.field_0x4b8 == 0)
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x29);
    if (_globals.field_0x4b8 == 0)
        _app.SetNghName("DEFAULT.NGH");
    _gd.SetGameState(4);
    _app.field_0x168 = 1;
    _globals.field_0x494 = 0;
    if (_fontman.IsValid(_globals.GetGameFontID()))
        mFont = _fontman.AddRef(_globals.GetGameFontID(), 0, 0);
    else
        mFont = 0;
    mSlideshow = new MMSTarget;
    UIAMBIENT::Instance()->InitAmbientSounds(UIAMBIENT::UIAMBIENT_FRONTEND);
}

#ifdef NON_MATCHING
// All 162 words match (2026-12-28). It is parked because it takes a pointer to
// UIDialog::ZeroInputCallback, which is in another file, and the rebuild links such a
// pointer only for the functions listed in rebuild/exceptions.txt.
void MMUTarget::CreateNewGameDialog()
{
    if (ShouldShowNewGameDialog()) {
        mDialog.field_0xc = 0;
        mDialog.mNumButtons = 2;
        mDialog.field_0x34 = _globals.GetNewUIString("no", 0);
        mDialog.field_0x38 = _globals.GetNewUIString("yes", 0);
        mDialog.field_0x30 = _globals.GetNewUIString("front_game_new", 0);
        mDialog.field_0x2c = _globals.GetMemCardString("ps2_newgame_body");
        mDialog.field_0x44 = 0x36D8A044;
        mDialog.field_0x1c = 1;
        mDialog.field_0x20 = 0;
        mDialog.field_0x14 = 0;
        mDialog.mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &MMUTarget::OnNewGameDialogClose);
        mDialog.mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::ZeroInputCallback);
        mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, mDialog, &UIDialog::ZeroInputCallback);
        mDialog.SpawnDialog();
    } else {
        LaunchNewGame();
    }
}
#endif
