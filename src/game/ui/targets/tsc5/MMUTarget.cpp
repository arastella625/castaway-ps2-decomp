#include "game/ui/targets/tsc5/MMUTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/NghResFile.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc6/MMSTarget.h"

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
