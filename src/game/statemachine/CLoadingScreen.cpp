#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/NewUIStrings.h"

// The cases are in the order of their strings in the game's data, which is also the order
// of the code blocks.
const char *CLoadingScreen::ModeToText(eLoadingScreenMode mode)
{
    switch (mode) {
    case TO_MAIN:
        return "To Main";
    case TO_PRE_GAME:
        return "To Pre-game";
    case TO_CAS:
        return "To CAS";
    case TO_FREEPLAY:
        return "To Freeplay";
    case TO_CAF:
        return "To CAF";
    case TO_LOT:
        return "To Lot";
    case FROM_CAS:
        return "From CAS";
    case TO_LOT_WITH_IRIS:
        return "To Lot with Iris";
    case TO_MAIN_WITH_IRIS:
        return "To Main with Iris";
    }
    return "unknown";
}

// Wii: GetNewUIString("loading_please_wait", 0) and the conversion to characters; PS2 inlines
// both, and keeps the unused 0x808-byte buffer in the frame.
const u16 *CLoadingScreen::GetLoadString()
{
    return _globals.GetNewUIStringInline("loading_please_wait", 0);
}
