#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"

// The pause loop, the filter, then each owned UI object deleted through its vtable and its
// pointer cleared, in this order. Wii calls DelVisibilityRef where PS2 calls AddVisibilityRef.
// Parked: the logic is complete, but the pause loop is a short loop whose closing branch GCC
// leaves in reorder mode, which tools/asm_filter.py refuses (the cXObject::Simulate case in
// HANDOFF.md). With the loop written as an if, dr.ps1 aligns 181 of 199 words, and the 18 that
// differ are the loop and the registers it shifts (the game keeps the count's base in s1).
#ifdef NON_MATCHING
H2DTarget::~H2DTarget()
{
    while (s_PauseCount)
        ReleasePause(false);
    _globals.mAptViewer->PopAptButtonFilter(mFilter);
    delete field_0xb4;
    field_0xb4 = 0;
    delete field_0xb0;
    field_0xb0 = 0;
    delete field_0xa8;
    field_0xa8 = 0;
    delete field_0x8c;
    field_0x8c = 0;
    delete field_0xa0;
    field_0xa0 = 0;
    delete field_0x9c;
    field_0x9c = 0;
    delete field_0x98;
    field_0x98 = 0;
    delete mActionMenu;
    mActionMenu = 0;
    delete field_0xac;
    field_0xac = 0;
    delete field_0xa4;
    field_0xa4 = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x39);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "H2DTarget::~H2DTarget");
}
#endif

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

// PS2 keeps only the first of the Wii's three variables (H2D_MaxHoverItems and
// H2D_IsWideScreen are Wii additions).
int H2DTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("H2D_exists", name))
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}
