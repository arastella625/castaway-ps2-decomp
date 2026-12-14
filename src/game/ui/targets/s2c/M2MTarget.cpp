#include "game/ui/targets/s2c/M2MTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/simulator/core/UIDialogInline.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

// PS2 calls AddVisibilityRef where Wii calls it too, first thing.
M2MTarget::~M2MTarget()
{
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "M2MTarget::~M2MTarget");
    if (field_0x1a0 != 5)
        UnloadDialog();
    UIObjectBaseClean();
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
}

void M2MTarget::ZeroInputCallback()
{
}

// Wii also handles state 5 (hide the widget); PS2 keeps only case 1.
void M2MTarget::DialogClosedCallback()
{
    if (field_0x128 == 1)
        ReturnFailureDestination();
}

// The save or load screen (0x37) and its strings.
void M2MTarget::UnloadDialog()
{
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
    PopButtonFilters();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x37);
    field_0x14c.erase(0, (u32)-1);
    for (int i = 0; i < 8; i++)
        field_0x150[i].erase(0, (u32)-1);
}

void M2MTarget::PopButtonFilters()
{
    if (mFilter) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
}

// Parked: 2 of 37 words. The device list's branch stores the device before the call to
// HideWidget, and the game fills the call's delay slot with that store where ours fills it with
// the argument move. Tried: the store as 0xff, as the slot's value, through a local, a pointer,
// an inline Reset on the port, nested ifs and early returns; all leave the same 2 words. Wii
// calls MemoryDevicePort_t::Reset there.
#ifdef NON_MATCHING
void M2MTarget::OnCancel()
{
    int state = field_0x128;
    if (state >= 0xc && (state < 0xe || state == 0x10)) {
        ReturnFailureDestination();
        return;
    }
    if (mPort.mDevice == 0xff) {
        field_0x128 = 1;
        HideWidget();
        field_0x1b4 = true;
    } else if (mPort.mSlot == 0xff) {
        mPort.mDevice = 0xff;
        HideWidget();
    }
}
#endif

// Picks the device first, then the slot. Devices 0 and 1 have a slot list (0x14D), others none.
void M2MTarget::OnSlotSelectItemSelected(int item, MemoryDevicePort_t &port) const
{
    if (port.mDevice == 0xff) {
        port.mDevice = item;
        if ((u32)item < 2)
            port.mSlot = 0x14d;
        else
            port.mSlot = 0xff;
    } else if (port.mSlot == 0xff) {
        port.mSlot = item;
    }
}

int M2MTarget::GetDevice() const
{
    return mPort.mDevice;
}

// Wii's, less its MMUTarget test in the second branch (Wii goes to 0x25 when the main menu's
// choice is 2). MEM_source says which screen started the save or load.
void M2MTarget::ReturnFailureDestination()
{
    if (field_0x128 == 0x10) {
        UIDB::UIDBSetInt("MEM_result", 0);
        switch (UIDB::UIDBGetInt("MEM_source")) {
        case 2:
            mNextState = 10;
            break;
        case 4:
        case 7:
        case 9:
            mNextState = 0x1d;
            break;
        case 8:
        case 10:
            _globals.field_0x4b8 = 1;
            mNextState = 0x33;
            break;
        }
    } else {
        mNextState = 0x23;
    }
    HideWidget();
    field_0x1a0 = 3;
}

void M2MTarget::HideWidget()
{
    field_0x1a0 = 0;
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("M2M");
    mReflow.Reflow_Visibility(false);
    mReflow.Reflow_Id("M2M_items");
    mReflow.Reflow_Visibility(false);
    mReflow.Reflow_Id("M2M_body");
    mReflow.Reflow_Visibility(false);
    mReflow.SubmitReflowBlock();
}

// PS2 does nothing in state 2, where Wii opens a SaveGameTarget.
void M2MTarget::OnSaveLoadFailed(bool retry)
{
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
    switch (field_0x128) {
    case 0x10:
        if (retry) {
            field_0x1a0 = 1;
            mPort.Reset();
            field_0x128 = field_0x12c;
            field_0x1b4 = true;
        } else {
            ReturnFailureDestination();
        }
        break;
    case 0xa:
        mPort.Reset();
        field_0x128 = field_0x12c;
        field_0x1b4 = true;
        break;
    case 2:
        break;
    default:
        mPort.Reset();
        if (field_0x128 == 0xb)
            field_0x128 = 0xa;
        field_0x1a0 = 1;
        break;
    }
}

// The game's strcpy copies from an array, so the call stays a call.
static const char sLoaded[] = "loaded";

// The Flash movie's layout: a fixed box width and type, and three box heights.
int M2MTarget::GetVariable(const char *name)
{
    char *text = (char *)SimsAptMalloc(0x80);
    text[0] = 0;
    if (UIObjectBase::varcmp("M2M_exists", name)) {
        strcpy(text, sLoaded);
    } else if (UIObjectBase::varcmp("M2M_swf_boxWidth", name)) {
        Sprintf(text, "%i", 0x1b0);
    } else if (UIObjectBase::varcmp("M2M_swf_Type", name)) {
        Sprintf(text, "%i", 2);
    } else if (UIObjectBase::varcmp("M2M_swf_boxHeight1", name)) {
        if (field_0x198 < 0)
            Sprintf(text, "%i", -1);
        else
            Sprintf(text, "%i", (int)((float)field_0x198 + 32.0f));
    } else if (UIObjectBase::varcmp("M2M_swf_boxHeight2", name)) {
        Sprintf(text, "%i", 0);
    } else if (UIObjectBase::varcmp("M2M_swf_boxHeight3", name)) {
        Sprintf(text, "%i", field_0x19c);
    }
    strlen(text);
    return (int)text;
}
static const u16 sEmpty[] = { 0 };

// The body names the step: choosing a card, then a saved game, for a save (state 0x10) or a
// load (0xA). M2M_item_text<n> fills in the list's item n for the same step.
int M2MTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (field_0x1a0 == 0) {
        ewcscpy(text, sEmpty);
    } else if (UIObjectBase::varcmp("M2M_body_text", name)) {
        switch (field_0x128) {
        case 0x10:
            if (mPort.mDevice == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_savegame_cardselect_body");
            else if (mPort.mSlot == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_savegame_gameselect_body");
            break;
        case 0xa:
            if (mPort.mDevice == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_loadgame_cardselect_body");
            else if (mPort.mSlot == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_loadgame_gameselect_body");
            break;
        }
        ewcscpy(text, field_0x14c.c_str());
    } else if (strncmp("M2M_item_text", name, 13) == 0) {
        int item = name[13] - '0';
        if (mPort.mDevice == 0xff)
            GetItemTextDeviceSelect(item, text);
        else if (mPort.mSlot == 0xff)
            GetItemTextSaveGameSelect(item, text);
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
// The buttons act only while the list is up (state 2). Select does nothing on PS2.
void M2MTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("M2M_loaded", name)) {
        mLoaded = true;
    } else if (UIObjectBase::varcmp("M2M_X_BUTTON", name)) {
        if (IsItemEnabled(mSelection) && field_0x1a0 == 2) {
            OnSlotSelectItemSelected(mSelection, mPort);
            UIDB::UIDBSetInt("SelectedSaveGame", mPort.mDevice);
            HideWidget();
        }
    } else if (UIObjectBase::varcmp("M2M_DPAD_UP", name)) {
        if (field_0x1a0 == 2)
            UpdateSelection(-1);
    } else if (UIObjectBase::varcmp("M2M_DPAD_DOWN", name)) {
        if (field_0x1a0 == 2)
            UpdateSelection(1);
    } else if (UIObjectBase::varcmp("M2M_SELECT_BUTTON", name)) {
    } else if (UIObjectBase::varcmp("M2M_CANCEL_BUTTON", name)) {
        if (field_0x1a0 == 2)
            OnCancel();
    }
}