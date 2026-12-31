#include "game/ui/targets/tsc5/TutorialGUIManager.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

UISimulatorSupport::TutorialGUIManager::~TutorialGUIManager()
{
    UIObjectBaseClean();
}

// TUH_exists tells the movie the target is loaded.
int UISimulatorSupport::TutorialGUIManager::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("TUH_exists", name))
        strcpy(value, sLoaded);
    strlen(value);
    return (int)value;
}

void UISimulatorSupport::TutorialGUIManager::DialogSelectionCallback(int selection)
{
    if (mCallback)
        mCallback(selection);
    mDialogOpen = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4e);
}

void UISimulatorSupport::TutorialGUIManager::DialogClosedCallback()
{
    if (mCallback)
        mCallback(-1);
    mDialogOpen = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4e);
}

UISimulatorSupport::TutorialGUIManager::TutorialGUIManager()
{
    mDialogOpen = 0;
    mCallback = 0;
    UI_OBJECT_FUNCTORS(TutorialGUIManager);
    mBankName = "TUH";
    UIObjectBaseInit();
    InstallGetVariableCommand("TUH_exists");
}

#ifdef NON_MATCHING
// Wii's name, a function of UISimulatorSupport there.
static inline IGoalUnlock *GetUnlockManagerFromFamily()
{
    Neighborhood *neighborhood = GetNeighborhood();
    if (neighborhood)
        return neighborhood->GetGoalAndUnlockData();
    return 0;
}

// Every word matches. Parked because it holds the constant of a pointer to a member function, which
// the rebuild accepts only by an exception.
// Shows a tutorial once, while tutorials are on: unlock 0x2B turns them on and 0x2A off again.
void UISimulatorSupport::TutorialGUIManager::TryCreateTutorialDialog(TutorialUnlockIndex index, char *title,
                                                                     char *body, bool newUI, bool grant,
                                                                     void (*callback)(int))
{
    mCallback = 0;
    IGoalUnlock *goals = GetUnlockManagerFromFamily();
    bool started = goals->IsUnlocked(IGoalUnlock::kMotive, 0x2B);
    bool finished = goals->IsUnlocked(IGoalUnlock::kMotive, 0x2A);
    if (!started || finished == true || goals->IsUnlocked(IGoalUnlock::kMotive, (s16)index))
        return;
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4e);
    mCallback = callback;
    if (grant)
        goals->GrantUnlock(IGoalUnlock::kMotive, (s16)index);
    mDialog.field_0x4 = 0;
    if (newUI) {
        mDialog.field_0x30 = _globals.GetNewUIString(title, 0);
        mDialog.field_0x2c = _globals.GetNewUIString(body, 0);
    } else {
        mDialog.field_0x30 = _globals.GetPDAString(title);
        mDialog.field_0x2c = _globals.GetPDAString(body);
    }
    mDialog.mNumButtons = 1;
    mDialog.field_0x34 = _globals.GetNewUIString("ok", 0);
    mDialog.mSelectionFunctor =
        makeFunctor((CBFunctor1<int> *)0, *this, &TutorialGUIManager::DialogSelectionCallback);
    mDialog.mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &TutorialGUIManager::DialogClosedCallback);
    mDialog.mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &TutorialGUIManager::DialogClosedCallback);
    mDialog.field_0x44 = 0x61373CC7;
    mDialog.field_0x14 = 1;
    mDialogOpen = 1;
    mDialog.SpawnDialog();
}
#endif
