#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

bool MemCardSaveLoad::IsDone()
{
    UIScreenManager *manager = _globals.mScreenManager;
    bool done = false;
    if (mState == 0xA) {
        int managed = manager->IsScreenManaged((UIScreenID)0x36);
        done = !managed;
    }
    return done;
}
