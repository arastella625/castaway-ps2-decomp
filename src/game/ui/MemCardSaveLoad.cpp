#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "base/core/EFileSystem.h"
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

MemCardSaveLoad::MemCardSaveLoad() : mState(4)
{
    mCardInSlot[0] = false;
    mCardInSlot[1] = false;
    mHardDiskReady = false;
    field_0x130 = 0;
    UI_OBJECT_FUNCTORS(MemCardSaveLoad);
    mBankName = "BootTarget";
    UIObjectBaseInit();
    mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &MemCardSaveLoad::SelectionCallback);
    mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &MemCardSaveLoad::ZeroInputCallback);
    mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &MemCardSaveLoad::DialogClosedCallback);
    field_0x8c = "BootTarget";
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    bool ready = _eorFileSys.HDDInitialized() && _eorFileSys.HDDReady();
    if (ready) {
        if (CheckStorageAgain())
            mState = 10;
    } else {
        switch (_eorFileSys.GetHDDState()) {
        case 3:
            if (CheckStorage() && (mCardInSlot[0] || mCardInSlot[1])) {
                mState = 10;
            } else {
                mState = 0;
                SpawnUnformattedDialog();
            }
            break;
        case 1:
            if (CheckStorage() && (mCardInSlot[0] || mCardInSlot[1])) {
                mState = 10;
            } else {
                mState = 1;
                SpawnNoFoldersDialog();
            }
            break;
        case 0:
            if (CheckStorage() && (mCardInSlot[0] || mCardInSlot[1])) {
                mState = 10;
            } else {
                mState = 2;
                SpawnNoFilesDialog();
            }
            break;
        case 2:
            if (CheckStorage() && (mCardInSlot[0] || mCardInSlot[1])) {
                mState = 10;
            } else {
                mState = 3;
                SpawnNoSpaceDialog();
            }
            break;
        default:
            SpawnCheckingDialog();
            field_0x12c = 1.0f;
            break;
        }
    }
    _globals.mAptViewer->mController = 1;
}

// PS2 only, as the four below. Names ours, from the strings.
void MemCardSaveLoad::SpawnNoSpaceDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_ok_nospace_hdd_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x20 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x1c = 0;
    UIDialog::field_0x4 = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void MemCardSaveLoad::SpawnUnformattedDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_boot_unformatted_hdd_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x20 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    UIDialog::field_0x4 = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void MemCardSaveLoad::SpawnNoFoldersDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_boot_nofolders_hdd_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x20 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    UIDialog::field_0x4 = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void MemCardSaveLoad::SpawnNoFilesDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_boot_nofiles_hdd_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x20 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    UIDialog::field_0x4 = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void MemCardSaveLoad::SpawnCheckingDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_info_checkingdata_body");
    field_0x34 = (const u16 *)"\0";
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 0;
    mNumButtons = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 1;
    SpawnDialog();
}
