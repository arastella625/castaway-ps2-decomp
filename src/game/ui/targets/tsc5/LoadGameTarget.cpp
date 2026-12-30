#include "game/ui/targets/tsc5/LoadGameTarget.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/UIDialog.h"
#include "common/EGlobal.h"
#include "engine/core/Background.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/BG.h"
#include "game/GameData.h"
#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/ui/core/OptionsRecon.h"

void LoadGameTarget::BGCall_PerformLoad()
{
    BG::s_bBGComplete = false;
    _pBackground->ExecuteArgRoutine(BGExec_PerformLoad, this);
}

// Runs on the background thread.
void LoadGameTarget::BGExec_PerformLoad(void *target)
{
    LoadGameTarget *self = (LoadGameTarget *)target;
    if (self)
        self->PerformLoad();
    BG::End();
}

// Loads the neighbourhood from the port; with bit 1 of the flags and no neighbourhood file
// loaded, also the memory card cache and the options.
bool LoadGameTarget::PerformLoad()
{
    // One variable for the 1 and the results: the game keeps both in one register.
    int result = 1;
    mLoaded = result;
    NghResFile file;
    NghResFile::ResetChecksums();
    NghResFile *loaded = 0;
    result = SimsMemCardWrap::LoadGame(mPort);
    if (result != 1) {
        Globs::pNghResFile->FlushAllData();
    } else {
        _gd.LoadSavedNeighborhood();
        loaded = Globs::pNghResFile;
    }
    if (result != 1) {
        mLoaded = false;
    } else if ((mFlags & 2) && loaded == 0) {
        file.SetStoreChecksum(false);
        result = file.GetMemoryCardCache()->LoadCacheFromMemoryCard(mPort, &file);
        if (result != 1) {
            mLoaded = false;
        } else {
            OptionsRecon options;
            if (options.ReadIn(mPort) != 1)
                mLoaded = false;
            else if (file.LoadFromMemoryCardCache() != 1)
                mLoaded = false;
        }
    }
    return mLoaded;
}

// One step a frame while the game loads in the background, with the buttons blocked: start,
// wait, finish. mState and field_0x138 are for the target's owner to read.
void LoadGameTarget::BackgroundPerformLoad()
{
    switch (mLoadStep) {
    case 0:
        if (BGCall_IsComplete()) {
            _pResLoader->EnableReloads(false);
            mFilter = _gpAptViewer->GetPlayersController()->AddFilter(
                0xFFFFFFFF, "BackGroundLoadGrabControl", 100);
            g_backgroundLoadInProgress = true;
            BGCall_PerformLoad();
            mLoadStep++;
        }
        field_0x138 = true;
        break;
    case 1:
        if (BGCall_IsComplete()) {
            g_backgroundLoadInProgress = false;
            _gpAptViewer->GetPlayersController()->RemoveFilter(mFilter);
            mLoadStep++;
        }
        field_0x138 = true;
        break;
    case 2:
        if (mLoaded) {
            mState = 6;
            field_0x138 = true;
        } else {
            HideDialog();
            mState = 5;
            field_0x138 = true;
        }
        _gd.ClearFlag(1);
        mLoadStep = 0;
        break;
    }
}

void LoadGameTarget::SpawnCheckingDialog(int)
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

void LoadGameTarget::SpawnDamagedDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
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

void LoadGameTarget::SpawnCorruptDialog()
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

void LoadGameTarget::SpawnWrongSavedGameDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_wrongsavedgame_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_wrongsavedgame_hdd_body");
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

void LoadGameTarget::SpawnNoSavedGameDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_nosavedgame_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_nosavedgame_hdd_body");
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

void LoadGameTarget::SpawnLoadConfirmDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_loadgame_confirm_memcard_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_yesno_loadgame_confirm_hdd_body");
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

void LoadGameTarget::SpawnLoadingDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_info_loadingdata_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_info_loadingdata_hdd_body");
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

void LoadGameTarget::SpawnLoadFailedDialog()
{
    HideDialog();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_loadfailed_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_ok_loadfailed_hdd_body");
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

void LoadGameTarget::SpawnMemCardRemovedDialog()
{
    mM2M->HideWidget();
    switch (mM2M->GetDevice()) {
    case 0:
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_ok_loadgame_memcardremoved_body");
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

void LoadGameTarget::SpawnLoadSucceededDialog()
{
    HideDialog();
    field_0x2c = _globals.GetMemCardString("ps2_ok_loadsuccess_body");
    field_0x34 = _globals.GetMemCardString("ok");
    field_0x38 = (const u16 *)"\0";
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 1;
    field_0x1c = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    SpawnDialog();
}

LoadGameTarget::LoadGameTarget(M2MTarget *m2m, const MemoryDevicePort_t &port, u32 flags)
    : mM2M(m2m), mPort(port), mState(-1), field_0x138(0), mLoadStep(0), mFlags(flags), field_0x144(0),
      mConfirmed(0), mLoaded(0), mTimer(0)
{
    M2MOwnedObject::field_0x0 = 0;
    UI_OBJECT_FUNCTORS(LoadGameTarget);
    mBankName = "LoadGameTarget";
    UIObjectBaseInit();
    mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &LoadGameTarget::SelectionCallback);
    mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &LoadGameTarget::ZeroInputCallback);
    mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &LoadGameTarget::DialogClosedCallback);
    field_0x8c = "LoadGameTarget";
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x10 = 0;
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
}

LoadGameTarget::~LoadGameTarget()
{
    UIObjectBaseClean();
}

int LoadGameTarget::GetResult()
{
    return M2MOwnedObject::field_0x0;
}

// The answers: 0 is yes, and 1 or a closed dialog no.
void LoadGameTarget::SelectionCallback(int selection)
{
    field_0x138 = true;
    switch (mState) {
    case 2:
        switch (selection) {
        case 0:
            mState = 3;
            mConfirmed = true;
            break;
        case 1:
        case 3:
            mState = 0x16;
            break;
        }
        break;
    case 6:
        M2MOwnedObject::field_0x0 = 1;
        break;
    case 8:
    case 11:
        M2MOwnedObject::field_0x0 = 6;
        break;
    default:
        mState = 0x16;
        break;
    }
}

void LoadGameTarget::ZeroInputCallback()
{
    switch (mState) {
    case 0:
        mState = 0x17;
        mTimer = 1.0f;
        break;
    case 4:
    case 0x12:
        field_0x138 = true;
        break;
    case 0x14:
        field_0x138 = true;
        break;
    }
}

// Is there a save on the port that can be loaded? Shows what is wrong if not.
bool LoadGameTarget::CheckSavedGame()
{
    bool damaged = true;
    if (SimsMemCardWrap::IsDamaged(mPort, damaged) == -1) {
        HideDialog();
        mState = 7;
        return false;
    }
    if (damaged) {
        mState = 10;
        SpawnDamagedDialog();
        return false;
    }
    bool corrupt = true;
    if (SimsMemCardWrap::IsCorrupt(mPort, corrupt) == -1) {
        HideDialog();
        mState = 7;
        return false;
    }
    if (corrupt) {
        mState = 11;
        SpawnCorruptDialog();
        return false;
    }
    bool formatted = false;
    int result = SimsMemCardWrap::IsFormatted(mPort.mDevice, formatted);
    if (result == -1) {
        HideDialog();
        mState = 7;
        return false;
    }
    if (result == -6) {
        mState = 11;
        SpawnCorruptDialog();
        return false;
    }
    if (!formatted) {
        if (mFlags & 1) {
            mState = 8;
            SpawnNoSavedGameDialog();
        } else {
            HideDialog();
            M2MOwnedObject::field_0x0 = 3;
        }
        return false;
    }
    bool saved = false;
    if (SimsMemCardWrap::HasSavedGame(mPort, saved) == -1) {
        HideDialog();
        mState = 7;
        return false;
    }
    if (!saved) {
        if (mFlags & 1) {
            mState = 8;
            SpawnNoSavedGameDialog();
        } else {
            HideDialog();
            M2MOwnedObject::field_0x0 = 3;
        }
        return false;
    }
    bool wrong = true;
    if (SimsMemCardWrap::IsWrongSavedGame(mPort, wrong) == -1) {
        HideDialog();
        mState = 7;
        return false;
    }
    if (wrong) {
        mState = 12;
        SpawnWrongSavedGameDialog();
        return false;
    }
    return true;
}

void LoadGameTarget::Update()
{
    if (M2MOwnedObject::field_0x0 || _globals.mG2D->HasPendingTransition())
        return;
    switch (mState) {
    case -1:
        mState = 0;
        SpawnCheckingDialog(0);
        break;
    case 0x16:
        M2MOwnedObject::field_0x0 = 2;
        return;
    case 7:
        mState = 0x15;
        SpawnMemCardRemovedDialog();
        break;
    case 0x17:
        if (mTimer > 0.0f) {
            mTimer -= _dt;
            if (mTimer < 0.0f) {
                mState = 1;
                field_0x138 = true;
            }
        }
        return;
    }
    if (mState != 0 && mState != 4 && mState != 0x12 && mState != 6 && mState != 0x16 && mState != 0x15 &&
        mState != 5) {
        bool present = false;
        SimsMemCardWrap::IsCardInSlot(mPort.mDevice, present);
        if (!present) {
            HideDialog();
            field_0x138 = 0;
            mState = 7;
            return;
        }
    }
    if (!field_0x138)
        return;
    field_0x138 = 0;
    switch (mState) {
    case 1:
        if (CheckSavedGame()) {
            if (mConfirmed)
                mState = 3;
            else
                mState = 2;
            field_0x138 = true;
        }
        break;
    case 0x14:
        SimsMemCardWrap::DeleteSavedGame(mPort);
        break;
    case 2:
        SpawnLoadConfirmDialog();
        break;
    case 3:
        mLoadStep = 0;
        mState = 4;
        _gd.SetFlag(1);
        SpawnLoadingDialog();
        break;
    case 4:
        BackgroundPerformLoad();
        break;
    case 6:
        SpawnLoadSucceededDialog();
        break;
    case 5:
        SpawnLoadFailedDialog();
        break;
    }
}
