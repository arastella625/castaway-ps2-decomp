#include "game/ui/targets/s2c/M2MTarget.h"
#include "base/core/EFileSystem.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/cas/CasUtils.h"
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
    } else if (mPort.mSaveNum == 0xff) {
        mPort.mDevice = (MemoryDevice_t)0xff;
        HideWidget();
    }
}
#endif

// Picks the device first, then the slot. Devices 0 and 1 have a slot list (0x14D), others none.
void M2MTarget::OnSlotSelectItemSelected(int item, MemoryDevicePort_t &port) const
{
    if (port.mDevice == 0xff) {
        port.mDevice = (MemoryDevice_t)item;
        if ((u32)item < 2)
            port.mSaveNum = (MemorySaveNum_t)0x14d;
        else
            port.mSaveNum = (MemorySaveNum_t)0xff;
    } else if (port.mSaveNum == 0xff) {
        port.mSaveNum = (MemorySaveNum_t)item;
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
            else if (mPort.mSaveNum == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_savegame_gameselect_body");
            break;
        case 0xa:
            if (mPort.mDevice == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_loadgame_cardselect_body");
            else if (mPort.mSaveNum == 0xff)
                field_0x14c = _globals.GetMemCardString("ps2_loadgame_gameselect_body");
            break;
        }
        ewcscpy(text, field_0x14c.c_str());
    } else if (strncmp("M2M_item_text", name, 13) == 0) {
        int item = name[13] - '0';
        if (mPort.mDevice == 0xff)
            GetItemTextDeviceSelect(item, text);
        else if (mPort.mSaveNum == 0xff)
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

inline bool M2MTarget::IsItemEnabledDeviceSelect(int item)
{
    bool enabled = false;
    switch (item) {
    case 0:
        if (SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, mCardInSlot[0]) != 1)
            mCardInSlot[0] = false;
        enabled = mCardInSlot[0];
        break;
    case 1:
        if (SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, mCardInSlot[1]) != 1)
            mCardInSlot[1] = false;
        enabled = mCardInSlot[1];
        break;
    case 2:
        enabled = true;
        break;
    }
    return enabled;
}

inline bool M2MTarget::IsItemEnabledSaveGameSelect(int item) const
{
    bool present = true;
    if (field_0x128 != 0x10) {
        MemoryDevicePort_t port(mPort.mDevice, (MemorySaveNum_t)item);
        SimsMemCardWrap::HasSavedGame(port, present);
    }
    return present;
}

int M2MTarget::IsItemEnabled(int item)
{
    bool enabled = true;
    if (field_0x1a0 == 0)
        enabled = false;
    else if (mPort.mDevice == 0xff)
        enabled = IsItemEnabledDeviceSelect(item);
    else if (mPort.mSaveNum == 0xff)
        enabled = IsItemEnabledSaveGameSelect(item);
    return enabled;
}

// The Flash names of the list items, like G2D_buttonN_Table. Name ours.
extern const char *M2M_itemN_Table[]; // 0x499808

inline void M2MTarget::ReflowButtonSelection()
{
    mReflow.OpenReflowBlock();
    for (int i = 0; i < mNumItems; i++) {
        mReflow.Reflow_Id(M2M_itemN_Table[i]);
        if (mSelection == i && IsItemEnabled(i)) {
            mItemSelected[i] = true;
            mReflow.Reflow_Action("Select");
        }
        if (mSelection != i) {
            mItemSelected[i] = false;
            mReflow.Reflow_Action("Unselect");
        }
    }
    mReflow.SubmitReflowBlock();
}

// Steps to the next device with a card in it, around the ends of the list.
void M2MTarget::UpdateSelection(int step)
{
    int start = mSelection;
    bool found = false;
    while (!found) {
        if (step < 0) {
            mSelection--;
            if (mSelection < 0)
                mSelection = mNumItems - 1;
        } else if (step > 0) {
            mSelection++;
            if (mSelection >= mNumItems)
                mSelection = 0;
        }
        if (IsItemEnabledDeviceSelect(mSelection) || mSelection == start)
            found = true;
        if (found && start != mSelection)
            ReflowButtonSelection();
    }
}

void M2MTarget::PushButtonFilters()
{
    mFilter = pushAptButtonFilterALL(mBankName);
}

// Asks the running save or load how it did.
void M2MTarget::PollLoadSaveTarget()
{
    if (field_0x124) {
        switch (field_0x124->Poll()) {
        case 4:
            if (field_0x128 == 0x10 || field_0x128 == 2)
                OnSaveLoadSucceed();
            else
                OnSaveLoadFailed(false);
            break;
        case 1:
            OnSaveLoadSucceed();
            break;
        case 2:
        case 3:
        case 5:
        case 7:
            OnSaveLoadFailed(false);
            break;
        case 9:
            OnSaveLoadFailed(true);
            break;
        case 6:
            ReturnFailureDestination();
            break;
        case 8:
            break;
        }
    }
}

// Wii: the same global, +0x3C0 there, and the same next state, 0x22.
void M2MTarget::StartLoadedGame()
{
    _globals.field_0x470 = 1;
    mNextState = 0x22;
    HideWidget();
    field_0x1a0 = 3;
}

// The devices (the hard disk is a third when it is there), then a card's eight slots.
inline int M2MTarget::OnGetNumItems(const MemoryDevicePort_t &port) const
{
    if (port.mDevice == 0xff) {
        bool hdd = false;
        if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDReady())
            hdd = true;
        if (hdd)
            return 3;
        return 2;
    }
    return port.mSaveNum == 0xff ? 8 : 0;
}

void M2MTarget::CalcNumItems()
{
    if (field_0x1a0 == 0)
        mNumItems = 1;
    else
        mNumItems = OnGetNumItems(mPort);
}

// After a load (0xA) the screen goes on to state 0xB; after a save (0x10) it leaves for the
// place MEM_source names. Wii also handles state 2.
void M2MTarget::OnSaveLoadSucceed()
{
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
    switch (field_0x128) {
    case 0x10:
        UIDB::UIDBSetInt("MEM_result", 1);
        switch (UIDB::UIDBGetInt("MEM_source")) {
        case 2:
            if (CasUtils::UseArchetype())
                mNextState = 7;
            else
                mNextState = 10;
            break;
        case 4:
            mNextState = 0x1a;
            break;
        case 7:
        case 8:
        case 9:
            mNextState = 1;
            break;
        case 10:
            mNextState = 0x31;
            break;
        }
        HideWidget();
        field_0x1a0 = 3;
        break;
    case 0xa:
        field_0x128 = 0xb;
        HideWidget();
        break;
    case 2:
        break;
    }
}

// The device list: two memory cards and the hard disk.
void M2MTarget::GetItemTextDeviceSelect(int item, u16 *text)
{
    switch (item) {
    case 0:
        field_0x150[item] = _globals.GetMemCardString("ps2_info_cardselect_memcard1");
        break;
    case 1:
        field_0x150[item] = _globals.GetMemCardString("ps2_info_cardselect_memcard2");
        break;
    case 2:
        field_0x150[item] = _globals.GetMemCardString("ps2_info_cardselect_hdd");
        break;
    default:
        field_0x150[item] = sEmpty;
        break;
    }
    ewcscpy(text, field_0x150[item].c_str());
}

// The first item that can be picked starts selected, or item 0 when none can.
void M2MTarget::FillWidget()
{
    mSelection = -1;
    CalcNumItems();
    for (int i = 0; i < mNumItems; i++) {
        if (IsItemEnabled(i) && mSelection == -1)
            mSelection = i;
    }
    if (mSelection == -1)
        mSelection = 0;
    SetupWidgetLayout();
    ReflowButtonSelection();
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("M2M_swf");
    mReflow.Reflow_SwfAnimation("a0");
    mReflow.SubmitReflowBlock();
}
