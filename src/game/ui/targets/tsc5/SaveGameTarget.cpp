#include "game/ui/targets/tsc5/SaveGameTarget.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Lot.h"
#include "game/UIDB.h"
#include "game/AptViewer.h"
#include "engine/utility/EVibrate.h"
#include "engine/utility/EController.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/graphics/EGraphics.h"
#include "base/ngc/ESleep.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/GameData.h"
#include "engine/core/EClockMan.h"
#include "common/EGlobal.h"
#include "engine/core/Background.h"
#include "game/BG.h"

void SaveGameTarget::SpawnFormatDecideDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_format_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 2;
    UIDialog::field_0x4 = 1;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatConfirmDialog()
{
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_formaterase_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 2;
    UIDialog::field_0x4 = 1;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatCancelDialog()
{
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_cancelformat_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 2;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatFailDialog()
{
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_badformat_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatSuccessDialog()
{
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_goodformat_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnOverwriteDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_overwrite_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_overwrite_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 2;
    UIDialog::field_0x4 = 1;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnSaveConfirmDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_savegame_confirm_memcard_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_savegame_confirm_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 2;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnSavingDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_info_savingdata_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_info_savingdata_hdd_body");
        break;
    }
    field_0x34 = (const u16 *)"\0";
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 0;
    mNumButtons = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 1;
    SpawnDialog();
}

void SaveGameTarget::SpawnSaveFailedDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_savefailed_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_savefailed_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnMemCardRemovedDialog()
{
    mM2M->HideWidget();
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_savegame_memcardremoved_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormattingDialog()
{
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_info_formatting_body");
        break;
    }
    field_0x34 = (const u16 *)"\0";
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 0;
    mNumButtons = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 1;
    SpawnDialog();
}

void SaveGameTarget::SpawnSaveSucceededDialog()
{
    HideDialog();
    field_0x2c = _globals.GetMemCardString("ps2_ok_savesuccess_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 1;
    mNumButtons = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

// Wii: _pEngine. PauseMusic and RestoreMusic clear and set the word at 0xC, as
// CHouseSelectMap and ESimsApp do around a load; EEngine's own layout is not read yet.
class EEngine;
extern EEngine *_pEngine; // 0x4A0708

// Wii's names, inlined on PS2: the music stops while the background thread saves.
inline void SaveGameTarget::PauseMusic()
{
    ((int *)_pEngine)[3] = 0;
}

inline void SaveGameTarget::RestoreMusic()
{
    ((int *)_pEngine)[3] = 1;
}

void SaveGameTarget::BGCall_SaveGame()
{
    BG::s_bBGComplete = false;
    _pBackground->ExecuteArgRoutine(BGExec_SaveGame, this);
}

// Runs on the background thread.
void SaveGameTarget::BGExec_SaveGame(void *target)
{
    SaveGameTarget *self = (SaveGameTarget *)target;
    if (self) {
        self->PauseMusic();
        self->mResult = SimsMemCardWrap::SaveGame(self->mPort, false);
        self->RestoreMusic();
    }
    BG::End();
}

// On a memory card the player may go on without saving; on the hard disk there is only "ok".
void SaveGameTarget::SpawnNoSpaceDialog(NoSpaceType type)
{
    bool canContinue = false;
    HideDialog();
    int device = mM2M->GetDevice();
    switch (device) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_nospace_body");
        canContinue = true;
        break;
    case 2:
        switch (type) {
        case NoSpaceType_Space:
            field_0x2c = _globals.GetMemCardString("ps2_ok_nospace_hdd_body");
            break;
        case NoSpaceType_Folders:
            field_0x2c = _globals.GetMemCardString("ps2_boot_nofolders_hdd_body");
            break;
        case NoSpaceType_Files:
            field_0x2c = _globals.GetMemCardString("ps2_boot_nofiles_hdd_body");
            break;
        }
        break;
    }
    if (canContinue) {
        field_0x34 = _globals.GetMemCardString("yes");
        field_0x38 = _globals.GetMemCardString("no");
        field_0x3c = (const u16 *)"\0";
        mNumButtons = 2;
        UIDialog::field_0x4 = 1;
    } else {
        field_0x34 = _globals.GetMemCardString("ok");
        field_0x38 = (const u16 *)"\0";
        field_0x3c = (const u16 *)"\0";
        mNumButtons = 1;
        UIDialog::field_0x4 = 0;
    }
    field_0x1c = 1;
    field_0xc = 0;
    SpawnDialog();
}

SaveGameTarget::~SaveGameTarget()
{
    UIObjectBaseClean();
}

void SaveGameTarget::Hide()
{
    HideDialog();
}

int SaveGameTarget::GetResult()
{
    return M2MOwnedObject::field_0x4;
}

// The answers: 0 is yes, and 1 or a closed dialog no.
void SaveGameTarget::SelectionCallback(int selection)
{
    field_0x138 = true;
    switch (mState) {
    case 10:
        switch (selection) {
        case 0:
            mState = 11;
            break;
        case 1:
        case 3:
            if (mFlags & 0x10) {
                field_0x138 = false;
                M2MOwnedObject::field_0x4 = 6;
            } else {
                mState = 0x15;
            }
            break;
        }
        break;
    case 11:
        switch (selection) {
        case 0:
            mState = 14;
            break;
        case 1:
        case 3:
            mState = 12;
            break;
        }
        break;
    case 12:
        switch (selection) {
        case 0:
            if (mFlags & 0x10) {
                field_0x138 = false;
                M2MOwnedObject::field_0x4 = 6;
            } else {
                mState = 0x15;
            }
            break;
        case 1:
        case 3:
            mState = 10;
            break;
        }
        break;
    case 16:
        mState = 0;
        break;
    case 8:
        switch (selection) {
        case 0:
            mState = 17;
            break;
        case 1:
        case 3:
            if (mFlags & 0x10) {
                field_0x138 = false;
                M2MOwnedObject::field_0x4 = 6;
            } else {
                mState = 0x15;
            }
            break;
        }
        break;
    case 2:
        switch (selection) {
        case 0:
            mState = 17;
            break;
        case 1:
        case 3:
            if (mFlags & 0x10) {
                field_0x138 = false;
                M2MOwnedObject::field_0x4 = 6;
            } else {
                mState = 0x15;
            }
            break;
        }
        break;
    case 20:
        M2MOwnedObject::field_0x4 = 1;
        break;
    case 9:
        switch (selection) {
        case 0:
            M2MOwnedObject::field_0x4 = 4;
            break;
        case 1:
            mState = 0x16;
            break;
        case 3:
            if (mFlags & 0x10) {
                field_0x138 = false;
                M2MOwnedObject::field_0x4 = 6;
            } else {
                mState = 0x16;
            }
            break;
        }
        break;
    default:
        mState = 0x15;
        break;
    }
}

void SaveGameTarget::ZeroInputCallback()
{
    switch (mState) {
    case 0:
        mTimer = 1.0f;
        break;
    case 14:
        mState = 15;
        field_0x154 = 0;
        field_0x138 = true;
        break;
    case 17:
        mState = 18;
        field_0x138 = true;
        break;
    }
}

void SaveGameTarget::SpawnCheckingDialog()
{
    mM2M->HideWidget();
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_info_checkingdata_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_info_checkingdata_hdd_body");
        break;
    }
    field_0x34 = (const u16 *)"\0";
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    field_0x1c = 0;
    mNumButtons = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 1;
    SpawnDialog();
}

void SaveGameTarget::SpawnCorruptDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_corrupt_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_corrupt_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnDamagedDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        // BUG: with bit 8 there is no string to look up.
        if (mFlags & 0x100)
            field_0x2c = _globals.GetMemCardString(0);
        else
            field_0x2c = _globals.GetMemCardString("ps2_ok_damaged_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_damaged_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

#ifdef NON_MATCHING
// 4 of 469 words differ (2026-12-28): the name's address and the shared callback's keep each
// other's saved register, s2 and s3. LoadGameTarget's constructor, the same source, matches.
// Tried the last four stores in other orders (6 words) and the result cleared elsewhere.
SaveGameTarget::SaveGameTarget(M2MTarget *m2m, const MemoryDevicePort_t &port, u32 flags)
    : mM2M(m2m), mPort(port), mState(0), field_0x138(true), mSaveStep(11), mFlags(flags), mResult(0),
      field_0x148(0), mSavedChangeHouse(0), mPausedHere(0), field_0x154(0), field_0x158(0), field_0x15c(0),
      mTimer(0)
{
    M2MOwnedObject::field_0x4 = 0;
    UI_OBJECT_FUNCTORS(SaveGameTarget);
    mBankName = "SaveGameTarget";
    UIObjectBaseInit();
    mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &SaveGameTarget::SelectionCallback);
    mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &SaveGameTarget::ZeroInputCallback);
    mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &SaveGameTarget::DialogClosedCallback);
    field_0x8c = "SaveGameTarget";
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x10 = 0;
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
}
#endif

#ifdef NON_MATCHING
// 25 of 179 words differ (2026-12-28), all in the last switch: ours shares one call between
// the three messages and the game has three. Tried else-ifs (29 words), `return true` last and
// every mix of `break` and `return` in the cases (25 to 114).
// Can the port take a save? With bit 6 of the flags the screen gives up without a message.
bool SaveGameTarget::CheckDevice()
{
    bool damaged = true;
    if (SimsMemCardWrap::IsDamaged(mPort, damaged) == -1) {
        HideDialog();
        mState = 3;
        return false;
    }
    if (damaged) {
        if (mFlags & 0x40) {
            HideDialog();
            field_0x138 = true;
            mState = 0x15;
            return false;
        }
        mState = 6;
        SpawnDamagedDialog();
        return false;
    }
    bool corrupt = true;
    if (SimsMemCardWrap::IsCorrupt(mPort, corrupt) == -1) {
        HideDialog();
        mState = 3;
        return false;
    }
    bool formatted = false;
    int result = SimsMemCardWrap::IsFormatted(mPort.mDevice, formatted);
    if (result == -1) {
        HideDialog();
        mState = 3;
        return false;
    }
    if (result == -6) {
        if (mFlags & 0x40) {
            HideDialog();
            field_0x138 = true;
            mState = 0x15;
            return false;
        }
        mState = 7;
        SpawnCorruptDialog();
        return false;
    }
    if (!formatted) {
        if (mFlags & 0x40) {
            HideDialog();
            field_0x138 = true;
            mState = 0x15;
            return false;
        }
        mState = 10;
        SpawnFormatDecideDialog();
        return false;
    }
    bool saved = false;
    if (SimsMemCardWrap::HasSavedGame(mPort, saved) == -1) {
        HideDialog();
        mState = 3;
        return false;
    }
    if (saved && !corrupt) {
        if (!(mFlags & 2)) {
            mState = 8;
            SpawnOverwriteDialog();
            return false;
        }
        return true;
    }
    if (corrupt)
        SimsMemCardWrap::DeleteSavedGame(mPort);
    bool enough = false;
    int lacking;
    if (SimsMemCardWrap::HasSpace(mPort.mDevice, enough, &lacking) == -1) {
        HideDialog();
        mState = 3;
        return false;
    }
    if (enough)
        return true;
    if (mFlags & 0x20) {
        HideDialog();
        mState = 0x15;
        M2MOwnedObject::field_0x4 = 7;
        return false;
    }
    if (mFlags & 0x40) {
        HideDialog();
        mState = 0x15;
        field_0x138 = true;
        return false;
    }
    mState = 9;
    switch (lacking) {
    case 1:
        SpawnNoSpaceDialog(NoSpaceType_Folders);
        return false;
    case 2:
        SpawnNoSpaceDialog(NoSpaceType_Files);
        return false;
    default:
        SpawnNoSpaceDialog(NoSpaceType_Space);
        return false;
    }
}
#endif

inline f32 QTimer::RealTime()
{
    return _pClockMan->GetSec(&_sysclock);
}

inline f32 QTimer::SetLastTime()
{
    mLast = RealTime();
    return GetLastTime();
}

inline f32 QTimer::LastTime()
{
    return RealTime() - mLast;
}

#ifdef NON_MATCHING
// 6 of 263 words differ (2026-12-28): the timer's store is in PerformSaveGame's delay slot in
// the game and before the call in ours. Tried locals for the time and the result, a pointer to
// the timer and a direct store (51 words).
void SaveGameTarget::Update()
{
    if (M2MOwnedObject::field_0x4 || _globals.mG2D->HasPendingTransition())
        return;
    if (mState == 3) {
        field_0x138 = false;
        mState = 4;
        SpawnMemCardRemovedDialog();
        return;
    }
    if (mState == 0) {
        if (mTimer > 0.0f) {
            mTimer -= _dt;
            if (mTimer <= 0.0f) {
                if (mFlags & 8) {
                    bool present = true;
                    SimsMemCardWrap::IsCardInSlot(mPort.mDevice, present);
                    if (!present) {
                        HideDialog();
                        field_0x138 = false;
                        M2MOwnedObject::field_0x4 = 5;
                    } else {
                        field_0x138 = true;
                        mState = 1;
                    }
                } else {
                    mState = 1;
                    field_0x138 = true;
                }
            }
        }
    }
    if (mState != 4 && mState != 0 && mState != 0x11 && mState != 14 && mState != 3 && mState != 0x15 &&
        mState != 0x13 && mState != 15 && mState != 0x14 && mState != 16 && mState != 13 &&
        !g_backgroundSaveInProgress) {
        bool present = true;
        int result = SimsMemCardWrap::IsCardInSlot(mPort.mDevice, present);
        if (mState == 0x12 && !present) {
            field_0x15c = true;
        } else if (result == 1 && !present) {
            HideDialog();
            mState = 3;
            return;
        }
    }
    if (!field_0x138)
        return;
    field_0x138 = false;
    switch (mState) {
    case 0:
        SpawnCheckingDialog();
        break;
    case 0x15:
        M2MOwnedObject::field_0x4 = 2;
        break;
    case 0x16:
        M2MOwnedObject::field_0x4 = 9;
        break;
    case 1:
        if (CheckDevice()) {
            if (field_0x154 && field_0x158)
                mState = 0x11;
            else
                mState = 2;
            field_0x138 = true;
        }
        break;
    case 10:
        SpawnFormatDecideDialog();
        break;
    case 11:
        SpawnFormatConfirmDialog();
        break;
    case 14:
        SpawnFormattingDialog();
        break;
    case 16:
        SpawnFormatSuccessDialog();
        break;
    case 13:
        SpawnFormatFailDialog();
        break;
    case 15: {
        field_0x158 = false;
        int result = SimsMemCardWrap::Format(mPort.mDevice);
        field_0x154 = true;
        HideDialog();
        if (result == 1) {
            field_0x138 = true;
            mState = 16;
            field_0x158 = true;
        } else {
            field_0x138 = true;
            mState = 13;
        }
        break;
    }
    case 12:
        SpawnFormatCancelDialog();
        break;
    case 0x13:
        SpawnSaveFailedDialog();
        break;
    case 2:
        SpawnSaveConfirmDialog();
        break;
    case 0x11:
        if (mFlags & 2) {
            HideDialog();
            M2MOwnedObject::field_0x4 = 1;
        } else {
            _gd.SetFlag(1);
            SpawnSavingDialog();
            field_0x15c = false;
            mSaveStep = 0;
        }
        break;
    case 0x12:
        switch (mSaveStep) {
        case 0:
            field_0x138 = true;
            mSaveTimer.SetLastTime();
            field_0x148 = PerformSaveGame();
            mSaveStep = 3;
        case 3:
        case 4:
        case 5:
        case 7:
        case 8:
        case 9:
        case 10:
            PerformSaveGame();
            break;
        case 11:
            break;
        }
        break;
    case 0x14:
        SpawnSaveSucceededDialog();
        break;
    }
}
#endif

// Wii: cSimulator::Pause, inlined on PS2.
static inline void PauseSimulator(cSimulator *simulator)
{
    simulator->field_0x98 = 0.0f;
    simulator->mGlobals[0x11] |= 1;
}

// One step of the save: pause the game, stop the loads and hold the picture, save on the
// background thread, then put everything back. The saving message stays for three seconds.
bool SaveGameTarget::PerformSaveGame()
{
    switch (mSaveStep) {
    case 0:
        mSavedChangeHouse = _gd.mChangeHouseFlag;
        _gd.mChangeHouseFlag = 0;
        mPausedHere = false;
        if (!gSimulator->IsPausedAtAllOutOfLine()) {
            PauseSimulator(gSimulator);
            mPausedHere = true;
        }
        if (_globals.mVibrate)
            _globals.mVibrate->StopAllVibration();
        if (!(mFlags & 1)) {
            Globs::pHouse->ComputeAndStoreLotData();
            Globs::pNeighborhood->SaveHouse(Globs::pNghResFile);
        }
        break;
    case 3:
        if (BGCall_IsComplete()) {
            mResult = 0;
            _pResLoader->EnableReloads(false);
            mFilter = _gpAptViewer->GetPlayersController()->AddFilter(0xFFFFFFFF, "BackGroundSaveGrabControl",
                                                                      100);
            _pResLoader->FlushCommandQueue();
            if (!mM2M->field_0x1c4) {
                EVec3 color;
                int alpha;
                _pGfx->GetBackgroundColor(color, alpha);
                _pGfx->SetBackgroundColor(color, alpha, false);
            }
            mFrames = 5;
            mSaveStep = 4;
            PerformSaveGame();
        }
        field_0x138 = true;
        break;
    case 4:
        if (mFrames-- <= 0) {
            mSaveStep = 5;
            PerformSaveGame();
        }
        field_0x138 = true;
        break;
    case 5:
        g_backgroundSaveInProgress = true;
        BGCall_SaveGame();
        field_0x138 = true;
        mSaveStep = 7;
        break;
    case 7:
        if (BGCall_IsComplete()) {
            g_backgroundSaveInProgress = false;
            mFrames = 1;
            mSaveStep = 8;
            PerformSaveGame();
        }
        field_0x138 = true;
        break;
    case 8:
        if (mFrames-- <= 0) {
            mSaveStep = 9;
            PerformSaveGame();
        }
        field_0x138 = true;
        break;
    case 9:
        if (!mM2M->field_0x1c4) {
            EVec3 color;
            int alpha;
            _pGfx->GetBackgroundColor(color, alpha);
            _pGfx->SetBackgroundColor(color, alpha, true);
        }
        _gpAptViewer->GetPlayersController()->RemoveFilter(mFilter);
        mSaveStep = 10;
        field_0x138 = true;
        break;
    case 10: {
        if (mPausedHere)
            gSimulator->Resume();
        _gd.mChangeHouseFlag = mSavedChangeHouse;
        if (mResult == 1) {
            UIDB::UIDBSetInt("SelectedSaveGame", mPort.mDevice);
            field_0x148 = true;
        }
        f32 left = 3.0f - mSaveTimer.LastTime();
        if (left > 0.0f) {
            ESleep sleep;
            sleep.Sleep((u32)(left * 1000.0f));
        }
        HideDialog();
        if (field_0x148) {
            mState = 0x14;
            field_0x138 = true;
        } else {
            mState = 0x13;
            field_0x138 = true;
        }
        _gd.ClearFlag(1);
        mSaveStep = 11;
        return field_0x148;
    }
    case 11:
        break;
    }
    return false;
}
