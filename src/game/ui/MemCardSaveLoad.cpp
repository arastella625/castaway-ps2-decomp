#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "game/AptViewer.h"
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

MemCardSaveLoad::~MemCardSaveLoad()
{
    _globals.mAptViewer->mController = -1;
    UIObjectBaseClean();
}

// The answers: 1 goes on, 0 or none ends the check. In states 0 to 3 any looks again.
void MemCardSaveLoad::SelectionCallback(int selection)
{
    switch (mState) {
    case 6:
        switch (selection) {
        case 0:
            mState = 9;
            break;
        case 1:
            mState = 5;
            break;
        case 3:
            mState = 9;
            break;
        }
        break;
    case 7:
        switch (selection) {
        case 0:
            mState = 9;
            break;
        case 1:
            mState = 8;
            break;
        case 3:
            mState = 9;
            break;
        }
        break;
    case 0:
    case 1:
    case 2:
    case 3:
        CheckStorageAgain();
        break;
    }
}

void MemCardSaveLoad::ZeroInputCallback()
{
    if (mState == 4) {
        mState = 11;
    } else if (CheckStorage()) {
        HideDialog();
        mState = 9;
    } else {
        HideDialog();
        mState = 5;
    }
}

void MemCardSaveLoad::DialogClosedCallback()
{
    if (mState == 9)
        mState = 10;
}

bool MemCardSaveLoad::CheckStorageAgain()
{
    if (CheckStorage()) {
        mState = 9;
        return true;
    }
    mState = 5;
    return false;
}
