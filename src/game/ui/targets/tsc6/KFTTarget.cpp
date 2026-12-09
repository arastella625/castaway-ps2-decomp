#include "game/ui/targets/tsc6/KFTTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/Plan.h"

// PS2 drops the Wii's controller cursor tracking.
void KFTTarget::Update()
{
    mInteractorManager.Update();
    mFireMarshall.LaunchWarnings();
}

int KFTTarget::end_dialog(bool accepted)
{
    if (_gd.field_0xbc == 3) {
        // As KBXTarget::EndDialog: a 64-bit code set to 1 over a 0 gives the game's movz.
        long code = 0;
        if (accepted)
            code = 1;
        cXObject::overrideDialogReturnCode = code;
    }
    mNotifyTarget->SetVariable("KFTNotifyComplete", accepted ? "0" : "1");
    return 1;
}

// The reverse of the Wii, which shows the pointer with the screen: PS2 has no pointer, so the
// screen takes the cursor's visibility reference while it shows and returns it when hidden.
void KFTTarget::VisibilityCallFunction(bool visible)
{
    if (visible) {
        UpdatedSelectedItemInfo();
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "KFTTarget::VisibilityCallFunction Show");
        UIObjectBase::AptViewer_CallFunction("kftShow", 0, 0, 0, 0);
    } else {
        mInteractorManager.Initialize();
        CURTarget::Instance()->AddVisibilityRef(mCursorRef, "KFTTarget::VisibilityCallFunction Hide");
        UIObjectBase::AptViewer_CallFunction("kftHide", 0, 0, 0, 0);
    }
}

// The indices of the records whose requirements are not met, as "07," for each, for the movie.
char *KFTTarget::GetUnavailableList()
{
    int size = mRecords.size() * 5 + 1;
    char *list = (char *)SimsAptMalloc(size);
    memset(list, 0, size);
    char *end = list;
    for (int i = 0; i < (int)mRecords.size(); i++) {
        if (mRecords[i] != 0 && !IsCraftingRequirementsMet(mRecords[i])) {
            Sprintf(end, "%2.2d,", i);
            end += strlen(end);
        }
    }
    return list;
}

// Wii's body: every ingredient in hand (unless the cheat ignores them) and every tool owned.
int KFTTarget::IsCraftingRequirementsMet(KFTRecord *record)
{
    if (record) {
        int met = 1;
        int i = 0;
        do {
            if (record->mIngredients[i] && !PlanManager::GetInstance()->IgnoringRequirements()
                && record->mIngredients[i]->mHave < record->mIngredients[i]->mNeed)
                met = 0;
            i++;
        } while (met && i < 5);
        i = 0;
        do {
            if (record->mTools[i] && !record->mTools[i]->mOwned)
                met = 0;
            i++;
        } while (met && i < 3);
        return met;
    }
    return 0;
}
