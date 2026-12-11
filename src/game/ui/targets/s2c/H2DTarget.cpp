#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/ACTTarget.h"
#include "game/ui/targets/tsc5/SWSTarget.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc6/KFTTarget.h"
#include "game/ui/targets/tsc6/PLNTarget.h"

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
    delete mSimSwitcher;
    mSimSwitcher = 0;
    delete field_0xa8;
    field_0xa8 = 0;
    delete field_0x8c;
    field_0x8c = 0;
    delete mAction;
    mAction = 0;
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

inline void IncPauseInline(bool sounds)
{
    if (H2DTarget::s_PauseCount == 0) {
        if (GetSimulator())
            GetSimulator()->Pause();
        if (sounds) {
            if (GetSoundPlayer())
                GetSoundPlayer()->PauseSounds();
        }
    }
    if (sounds) {
        if (GetSoundPlayer())
            GetSoundPlayer()->SetGameMode(6);
    }
    H2DTarget::s_PauseCount++;
}

void H2DTarget::IncPause(bool sounds)
{
    IncPauseInline(sounds);
}

void H2DTarget::ReleasePause(bool sounds)
{
    if (s_PauseCount)
        s_PauseCount--;
    if ((u32)s_PauseCount < 2 && sounds) {
        if (GetSoundPlayer() && GetSimulator()) {
            GetSoundPlayer()->SetGameMode(1);
            GetSoundPlayer()->ResumeSounds();
        }
    }
    if (s_PauseCount == 0 && GetSimulator() && GetSoundPlayer())
        GetSimulator()->Resume();
}

// One kind of plan goes straight to the crafting screen; more open a picker first, the plans one
// or, when they are all clothing, the clothing one. GameData +0xBC remembers which.
bool H2DTarget::AutolaunchCrafting(int station)
{
    bool launched = false;
    PLNTarget::m_object = station;
    PlanManager *manager = PlanManager::GetInstance();
    const Plan *plan = manager->GetPlan(0, 0, station);
    if (plan == 0) {
        UIAUDIO::Instance()->PlaySound(0x3804219F);
        return false;
    }
    int clothing = 0;
    int type = 0;
    bool several = false;
    do {
        if (KFTTarget::IsClothingType(plan->field_0x2))
            clothing = plan->field_0x2;
        else if (type == 0)
            type = plan->field_0x2;
        else if (plan->field_0x2 != type)
            several = true;
        plan = manager->GetPlan(0, plan, station);
    } while (plan);
    IncPauseInline(false);
    if (several || (clothing && type)) {
        _gd.field_0xbc = 1;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2C);
        launched = true;
    } else if (clothing) {
        _gd.field_0xbc = 2;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2D);
        launched = true;
    } else if (type) {
        _gd.field_0xbc = 3;
        launched = true;
        field_0xb4 = new KFTTarget(station, this);
    }
    return launched;
}

s16 H2DTarget::GetCraftingResult()
{
    return KFTTarget::m_planCrafted;
}

void H2DTarget::ToggleHutObjectTransparency()
{
    UIAUDIO::Instance()->PlaySound(0x427A1515);
    switch (_globals.mHutTransparency) {
    case 0:
        _globals.mHutTransparency = 1;
        break;
    case 1:
        _globals.mHutTransparency = 2;
        break;
    case 2:
        _globals.mHutTransparency = 0;
        break;
    }
}

// Forwarders to the action queue and the Sim switcher.
void H2DTarget::AddAction(const Interaction *action, const BString2 &name, u32 icon,
                          ERShader *shader, u32 insertGUID) const
{
    if (mAction)
        mAction->AddAction(action, name, icon, shader, insertGUID);
}

void H2DTarget::ActivateSimSwitcher()
{
    if (mSimSwitcher)
        mSimSwitcher->ActivateSimSwitcher();
}

void H2DTarget::DeactivateSimSwitcher()
{
    if (mSimSwitcher)
        mSimSwitcher->DeactivateSimSwitcher();
}

void H2DTarget::RemoveAction(const Interaction *action) const
{
    if (mAction)
        mAction->RemoveAction(action);
}

void H2DTarget::NotifyLotEndOccured()
{
}
