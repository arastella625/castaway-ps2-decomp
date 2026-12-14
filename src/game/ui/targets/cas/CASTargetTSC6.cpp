#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/UIDB.h"
#include "game/cas/CasSimDescription.h"
#include "game/ui/targets/cas/CASArchetypeTarget.h"
#include "game/ui/core/UIScreenManager.h"

void CASTargetTSC6::HideFlashUIScreen()
{
    AptViewer_CallFunction("cmuHide", 0, 0, 0, 0);
}

// The Wii's version also sizes the pointer grid.
void CASTargetTSC6::RefreshCurrentScreen()
{
    char screen[0x10];
    Sprintf(screen, "%d", mCurrentState.mScreen);
    const char *const args[] = { mCurrentState.mScreenName, screen };
    AptViewer_CallFunction("cmuRefresh", 0, 0, 2, args);
}

// The same for a given state. Wii also sizes the pointer grid.
void CASTargetTSC6::RefreshFlashUIScreen(CASUIScreenState state)
{
    char screen[0x10];
    Sprintf(screen, "%d", state.mScreen);
    const char *const args[] = { state.mScreenName, screen };
    AptViewer_CallFunction("cmuRefresh", 0, 0, 2, args);
}

CASTargetTSC6 *CASTargetTSC6::GetCASTarget()
{
    return this;
}

// The focus of the current screen, from a copy of its state.
int CASTargetTSC6::GetCurrentUIFocus() const
{
    return GetCurrentUIFocus(mCurrentState);
}

int CASTargetTSC6::ConvertUIFocusToEventFocus(int focus) const
{
    return 0;
}

// The Wii's version also calls the movie's start function.
void CASTargetTSC6::GotoInitialScreen()
{
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x1b);
}

bool CASTargetTSC6::IsViewingMirror() const
{
    return field_0xb8->GetCasMode() != 3;
}

void CASTargetTSC6::EnterCASEditMode(CasSimState *state)
{
    ChangeMediator(0, state);
    UIDB::UIDBSetInt("CAS_gender", 1);
    if (mMediator->GetCasMode() == 9)
        OverlayNewFlashScreen(SCREEN_PET_MAIN, 0);
    else
        OverlayNewFlashScreen(SCREEN_MAIN, 0);
}

void CASTargetTSC6::OverlayArchetypeScreen()
{
    HideFlashUIScreen();
    field_0x394 = new CASArchetypeTarget(*field_0xb8);
}

void CASTargetTSC6::SaveName()
{
    const u16 *first = UIDB::UIDBGetString("Player1FirstName");
    const u16 *last = UIDB::UIDBGetString("Player1LastName");
    UIDB::UIDBSetString("FamilyName", UIDB::UIDBGetString("Player1LastName"));
    ewcsncpy(mMediator->GetEditSimDescription()->firstName, first, 0x20);
    ewcsncpy(mMediator->GetEditSimDescription()->lastName, last, 0x20);
}
