#include "game/ui/targets/tsc5/SaveGameTarget.h"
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
