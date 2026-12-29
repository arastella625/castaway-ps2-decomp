#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "base/core/EFileSystem.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/SimsMemCardWrap.h"
#include "game/UIDB.h"
#include "game/ui/targets/s2c/G2DTarget.h"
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

// PS2 only, and the name ours, as for the two below: true when a card came or went, with the
// two flags brought up to date.
bool MemCardSaveLoad::HaveCardsChanged()
{
    bool cards[2];
    cards[0] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, cards[0]);
    cards[1] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, cards[1]);
    if (cards[0] != mCardInSlot[0] || cards[1] != mCardInSlot[1]) {
        mCardInSlot[0] = cards[0];
        mCardInSlot[1] = cards[1];
        return true;
    }
    return false;
}

void MemCardSaveLoad::Update()
{
    if (_globals.mG2D->HasPendingTransition())
        return;
    switch (mState) {
    case 11:
        if (field_0x12c > 0.0f) {
            field_0x12c -= _dt;
            if (field_0x12c <= 0.0f) {
                HideDialog();
                if (CheckStorageAgain()) {
                    if (field_0x130 == 0 && !mCardInSlot[0] && mCardInSlot[1]) {
                        UIDB::UIDBSetInt("SelectedSaveGame", 1);
                        SpawnCheckingDialog();
                        mState = 4;
                        field_0x12c = 1.0f;
                        field_0x130 = 1;
                    } else if (!mCardInSlot[0] && !mCardInSlot[1]) {
                        mState = 7;
                        SpawnNoMemCardsDialog();
                        field_0x130 = 1;
                    } else {
                        mState = 10;
                    }
                } else if (field_0x130 == 0 && mCardInSlot[1]) {
                    UIDB::UIDBSetInt("SelectedSaveGame", 1);
                    SpawnCheckingDialog();
                    mState = 4;
                    field_0x12c = 1.0f;
                    field_0x130 = 1;
                }
            }
        }
        break;
    case 5:
        mState = 6;
        SpawnCardsFullDialog();
        break;
    case 6:
        if (HaveCardsChanged()) {
            HideDialog();
            if (mCardInSlot[0] || mCardInSlot[1] || mHardDiskReady) {
                CheckStorageAgain();
            } else {
                mState = 7;
                SpawnNoMemCardsDialog();
            }
        }
        break;
    case 7:
        if (HaveCardsChanged()) {
            if (CheckStorageAgain()) {
                SpawnCheckingDialog();
                mState = 11;
                field_0x12c = 1.0f;
            } else {
                HideDialog();
            }
        }
        break;
    case 8:
        if (CheckStorageAgain()) {
            if (!mCardInSlot[0] && !mCardInSlot[1]) {
                mState = 7;
                SpawnNoMemCardsDialog();
            } else {
                mState = 10;
            }
        }
        break;
    }
}

void MemCardSaveLoad::SpawnCardsFullDialog()
{
    if (mCardInSlot[1] && mCardInSlot[0])
        field_0x2c = _globals.GetMemCardString("ps2_boot_nospace_bothcards_body");
    else
        field_0x2c = _globals.GetMemCardString("ps2_boot_nospace_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x20 = 1;
    UIDialog::field_0x4 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x1c = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void MemCardSaveLoad::SpawnNoMemCardsDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_boot_nomemcards_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x20 = 1;
    UIDialog::field_0x4 = 1;
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x1c = 0;
    field_0x10 = 0;
    field_0xc = 0;
    SpawnDialog();
}

// False when there is somewhere to save but no room: every card is formatted, without a saved
// game and too full, and the hard disk isn't ready.
bool MemCardSaveLoad::CheckStorage()
{
    mCardInSlot[0] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, mCardInSlot[0]);
    mCardInSlot[1] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, mCardInSlot[1]);
    bool ready = _eorFileSys.HDDInitialized() && _eorFileSys.HDDReady();
    mHardDiskReady = ready;
    bool any = true;
    if (!mCardInSlot[0] && !mCardInSlot[1] && !mHardDiskReady)
        any = false;
    if (!any)
        return true;
    bool formatted = true;
    bool enough = false;
    bool present = false;
    if (mCardInSlot[0]) {
        UIDB::UIDBSetInt("SelectedSaveGame", 0);
        SimsMemCardWrap::IsFormatted((MemoryDevice_t)0, formatted);
        if (!formatted)
            return true;
        SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t((MemoryDevice_t)0, (MemorySaveNum_t)0x14d), present);
        if (present)
            return true;
        SimsMemCardWrap::HasSpace((MemoryDevice_t)0, enough, 0);
        if (enough)
            return true;
    }
    if (mCardInSlot[1]) {
        UIDB::UIDBSetInt("SelectedSaveGame", 1);
        SimsMemCardWrap::IsFormatted((MemoryDevice_t)1, formatted);
        if (!formatted)
            return true;
        SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t((MemoryDevice_t)1, (MemorySaveNum_t)0x14d), present);
        if (present)
            return true;
        SimsMemCardWrap::HasSpace((MemoryDevice_t)1, enough, 0);
        if (enough)
            return true;
    }
    return mHardDiskReady != 0;
}
