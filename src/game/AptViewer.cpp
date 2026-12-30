#include "game/AptViewer.h"
#include "AptValueFactory.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/GameData.h"

// Wii's names (code/Apt).
void AptLoadAnimation(const char *file, const char *target); // 0x3618F0
void AptUpdate(u32 ms);                                      // 0x362EF0

void AptViewer::CallFunction(char *name, char *result, char *target, int count, ...) const
{
}

AptValue *loadVariables(const char *url)
{
    return AptValueFactory::CreateString("company=E%20A&game=sims&function=loadVariables");
}

AptValue *loadVariablesNULL()
{
    return AptValueFactory::CreateString("loadVariablesNULL");
}

bool GetAptAuxAsyncFlashLoadQueueEmpty()
{
    return bAptAuxAsyncFlashLoadQueueEmpty;
}

// Loads nothing over the running movie, then lets Flash settle for two and a half seconds.
void AptViewer::UnLoad()
{
    if (mLoaded) {
        AptLoadAnimation("", "_level0");
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        AptUpdate(500);
        mLoaded = 0;
    }
}

int AptViewer::NewReadController(int, bool, int, bool)
{
    for (int i = 0; i < 2; i++) {
        if (_pCtrlMan->GetPlayerMapped() && _pCtrlMan->GetPlayerControllerIndex() == i)
            OnePlayerReadController(0, i);
        else if (mController != -1)
            OnePlayerReadController(mController, i);
    }
    return 0;
}

u32 AptViewer::PushAptButtonFilter(const char *name)
{
    if (!mUseButtonFilters)
        return 0;
    int i = mButtonFilter;
    u32 id = 0;
    if (i < 10) {
        EController *controller = GetPlayersController();
        if (controller) {
            if (mButtonFilters[i].mId)
                i++;
            mButtonFilter = i;
            id = controller->AddFilter(0, name, 100);
            mButtonFilters[i].mId = id;
            mButtonFilters[i].mName = name;
        }
    }
    return id;
}

void AptViewer::AddCmdToAptButtonFilter(u32 id, ECTRL_CMD cmd)
{
    if (mUseButtonFilters && cmd < 0x3b) {
        EController *controller = GetPlayersController();
        if (controller)
            controller->AddCmdToFilter(id, cmd);
    }
}

void AptViewer::RemoveCmdFromAptButtonFilter(u32 id, ECTRL_CMD cmd)
{
    if (mUseButtonFilters && cmd < 0x3b) {
        EController *controller = GetPlayersController();
        if (controller)
            controller->RemoveCmdFromFilter(id, cmd);
    }
}

u32 AptViewer::GetCurrentAptButtonFilter() const
{
    if (!mUseButtonFilters)
        return 0xffffffff;
    return mButtonFilters[mButtonFilter].mId;
}

// The player's pad, or before one is chosen the pad in use. The second pad doesn't count while
// _gd + 0x40 is set, which the Wii doesn't test.
EController *AptViewer::GetPlayersController() const
{
    EController *controller = 0;
    if (_pCtrlMan->GetPlayerMapped()) {
        controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    } else {
        int pad = _pCtrlMan->FindActiveController();
        if (pad != -1 && (pad == 0 || (pad == 1 && _gd.field_0x40 == 0)))
            controller = _pCtrlMan->GetController(pad);
    }
    return controller;
}

int AptViewer::AllowControllerReading(bool allow)
{
    int old = mAllowControllerReading;
    mAllowControllerReading = allow;
    return old;
}
