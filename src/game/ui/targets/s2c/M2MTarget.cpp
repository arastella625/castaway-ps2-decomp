#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/AptParagraph.h"
#include "game/ui/targets/tsc5/SaveGameTarget.h"
#include "game/ui/targets/tsc5/LoadGameTarget.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/Neighborhood.h"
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
#include "game/GameData.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/targets/tsc5/MMUTarget.h"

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
        mPort.Reset();
        HideWidget();
    }
}

void M2MTarget::PrepareNewGame()
{
    field_0x1b4 = true;
}

// PS2: a memory card in either slot, or a hard disk that is ready. Wii always answers true.
bool M2MTarget::DoesMemoryDeviceExist() const
{
    bool cards[2];
    long disk = false;
    cards[0] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, cards[0]);
    cards[1] = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, cards[1]);
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDReady())
        disk = true;
    return cards[0] || cards[1] || disk;
}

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
inline void M2MTarget::ReturnFailureDestinationInline()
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

void M2MTarget::ReturnFailureDestination()
{
    ReturnFailureDestinationInline();
}

inline void M2MTarget::HideWidgetInline()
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

void M2MTarget::HideWidget()
{
    HideWidgetInline();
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
        switch (field_0x124->GetResult()) {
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

// Wii: UIDialog::HideDialog, inlined on PS2.
inline void M2MTarget::HideDialogInline()
{
    field_0x2c.erase(0, (u32)-1);
    field_0x34.erase(0, (u32)-1);
    field_0x38.erase(0, (u32)-1);
    field_0x3c.erase(0, (u32)-1);
    _globals.mG2D->HideDialogInline();
}

void M2MTarget::Update()
{
    if (!mLoaded || field_0x1a0 == 5)
        return;
    if (_globals.mG2D->HasPendingTransition())
        return;
    if (!_globals.mG2D || !_globals.mG2D->mSpawned) {
        if (field_0x1a4 != field_0x1a0 || field_0x1a4 == 1)
            UpdateWidgetState();
    }
    if (field_0x1a0 == 4) {
        if (_globals.mScreenManager->IsUIScreenUnloaded((UIScreenID)0x37)) {
            UnloadDialog();
            field_0x1a0 = 5;
        }
        return;
    }
    if (field_0x1b4) {
        field_0x1b4 = false;
        switch (field_0x128) {
        case 9:
            field_0x128 = 6;
            SpawnContinueNoMemCardDialog();
            break;
        case 0: {
            MMUTarget *menu = (MMUTarget *)_gd.mMainMenuUI;
            if (menu) {
                switch (menu->mChoice) {
                case 2:
                    PrepareNewGame();
                    break;
                case 0:
                    PrepareLoadGame();
                    break;
                }
            } else {
                PrepareLoadGame();
            }
            break;
        }
        case 7:
            SpawnNoSpaceDialog((NoSpaceType)0);
            break;
        case 8:
            SpawnNoSpaceDialog((NoSpaceType)2);
            break;
        case 4:
            SpawnConfirmStartNewGameDialog();
            break;
        }
    }
    if (field_0x128 == 0xb)
        StartLoadedGame();
    if (field_0x128 == 6 && field_0x1a0 != 1 && DoesMemoryDeviceExist()) {
        HideDialogInline();
        _globals.field_0x470 = 0;
        field_0x128 = 10;
        field_0x1a0 = 1;
    }
    if (field_0x1a0 == 2 && mPort.mDevice == 0xff && (field_0x128 == 10 || field_0x128 == 0x10)) {
        bool card1 = false;
        SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, card1);
        bool card2 = false;
        SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, card2);
        bool disk = _eorFileSys.HDDInitialized() && _eorFileSys.HDDReady();
        if (field_0x128 == 10 && !card1 && !card2 && !disk) {
            field_0x128 = 6;
            SpawnContinueNoMemCardDialog();
        } else if (card1 != mCardInSlot[0] || card2 != mCardInSlot[1]) {
            field_0x1a0 = 1;
        }
    }
    PollLoadSaveTarget();
}

// A button of one of the dialogs above; 0 is the first and 3 is what a time limit picks.
void M2MTarget::SelectionCallback(int selection)
{
    field_0x1b4 = true;
    int source = UIDB::UIDBGetInt("MEM_source");
    switch (field_0x128) {
    case 0xc:
        switch (selection) {
        case 0:
            field_0x1a0 = 1;
            field_0x128 = 0x10;
            field_0x12c = 0x10;
            break;
        case 1:
            UIDB::UIDBSetInt("MEM_result", 1);
            switch (source) {
            case 2:
                if (CasUtils::UseArchetype())
                    mNextState = 7;
                else
                    mNextState = 10;
                break;
            case 7:
                mNextState = 1;
                break;
            case 8:
                mNextState = 4;
                break;
            }
            HideWidget();
            field_0x1a0 = 3;
            break;
        case 2:
        case 3:
            UIDB::UIDBSetInt("MEM_result", 0);
            switch (source) {
            case 2:
                mNextState = 10;
                break;
            case 7:
            case 9:
                mNextState = 0x1d;
                break;
            case 8:
                _globals.field_0x4b8 = 1;
                mNextState = 0x31;
                break;
            }
            HideWidget();
            field_0x1a0 = 3;
            break;
        }
        break;
    case 3:
        break;
    case 0xd:
        switch (selection) {
        case 0:
            mNextState = 1;
            HideWidget();
            field_0x1a0 = 3;
            break;
        case 1:
        case 3:
            mNextState = 0x1d;
            HideWidget();
            field_0x1a0 = 3;
            break;
        }
        break;
    case 6:
    case 10:
        switch (selection) {
        case 0:
            if (DoesMemoryDeviceExist()) {
                field_0x1a0 = 1;
                field_0x128 = 10;
            } else {
                field_0x128 = 9;
                HideWidget();
            }
            break;
        case 1:
        case 3:
            field_0x128 = 1;
            break;
        }
        break;
    case 4:
        switch (selection) {
        case 0:
            field_0x128 = 5;
            break;
        case 1:
        case 3:
            field_0x128 = 1;
            break;
        }
        break;
    }
}

// The eight saves of the chosen device, each named by whether its place is taken.
void M2MTarget::GetItemTextSaveGameSelect(int item, u16 *text)
{
    bool present = false;
    SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t(mPort.mDevice, (MemorySaveNum_t)item), present);
    switch (item) {
    case 0:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect1")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave1");
        break;
    case 1:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect2")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave2");
        break;
    case 2:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect3")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave3");
        break;
    case 3:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect4")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave4");
        break;
    case 4:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect5")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave5");
        break;
    case 5:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect6")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave6");
        break;
    case 6:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect7")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave7");
        break;
    case 7:
        field_0x150[item] = present ? _globals.GetMemCardString("ps2_info_gameselect8")
                                    : _globals.GetMemCardString("ps2_info_gameselect_nosave8");
        break;
    default:
        field_0x150[item] = sEmpty;
        break;
    }
    ewcscpy(text, field_0x150[item].c_str());
}

M2MTarget::M2MTarget()
    : field_0x124(0), field_0x128(0), mLoaded(false), field_0x198(-1), field_0x19c(0), field_0x1a0(0),
      field_0x1a4(0)
{
    mCardInSlot[0] = false;
    mCardInSlot[1] = false;
    field_0x1b4 = false;
    mNumItems = 0;
    mSelection = 0;
    mNextState = 0;
    UI_OBJECT_FUNCTORS(M2MTarget);
    mBankName = "M2MTarget";
    UIObjectBaseInit();
    mSelectionFunctor = makeFunctor((CBFunctor1<int> *)0, *this, &M2MTarget::SelectionCallback);
    mZeroInputFunctor = makeFunctor((CBFunctor0 *)0, *this, &M2MTarget::ZeroInputCallback);
    mClosedFunctor = makeFunctor((CBFunctor0 *)0, *this, &M2MTarget::DialogClosedCallback);
    field_0x8c = "M2MTarget";
    UIDialog::field_0x8 = 3;
    field_0x14 = 0;
    field_0x10 = 0;
    InstallGetVariableCommand("M2M_exists");
    InstallGetVariableCommand("M2M_swf_Type");
    InstallGetVariableCommand("M2M_swf_boxWidth");
    InstallGetVariableCommand("M2M_swf_boxHeight1");
    InstallGetVariableCommand("M2M_swf_boxHeight2");
    InstallGetVariableCommand("M2M_swf_boxHeight3");
    InstallGetVariableCommand("M2M_body_text");
    InstallSetVariableCommand("M2M_loaded");
    InstallSetVariableCommand("M2M_DPAD_UP");
    InstallSetVariableCommand("M2M_DPAD_DOWN");
    InstallSetVariableCommand("M2M_X_BUTTON");
    InstallSetVariableCommand("M2M_SELECT_BUTTON");
    InstallSetVariableCommand("M2M_CANCEL_BUTTON");
    InstallGetLocalizableCommand("M2M_body_text");
    InstallGetLocalizableCommand("M2M_item_text0");
    InstallGetLocalizableCommand("M2M_item_text1");
    InstallGetLocalizableCommand("M2M_item_text2");
    InstallGetLocalizableCommand("M2M_item_text3");
    InstallGetLocalizableCommand("M2M_item_text4");
    InstallGetLocalizableCommand("M2M_item_text5");
    InstallGetLocalizableCommand("M2M_item_text6");
    InstallGetLocalizableCommand("M2M_item_text7");
    Install2DObject("M2M_icon", 0x9F93FF74, 0);
    for (int i = 0; i < 8; i++)
        mItemSelected[i] = false;
    InstallAudio("M2M_NAVIGATE_SOUND", 0x64AC15);
    InstallAudio("M2M_SELECT_SOUND", 0x374BDCEA);
    InstallAudio("M2M_BADSELECT_SOUND", 0x48AE94F);
    mPort.Reset();
    int source = UIDB::UIDBGetInt("MEM_source");
    field_0x1c4 = false;
    field_0x1c8 = false;
    if (source == 2)
        field_0x1c4 = true;
    if (source == 8 || source == 10)
        field_0x1c8 = true;
    PushButtonFilters();
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "M2MTarget::M2MTarget");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    UIScreenManager *screens = _globals.mScreenManager;
    if (!screens->IsScreenManaged((UIScreenID)0x37))
        screens->LoadUIScreen((UIScreenID)0x37);
    switch (source) {
    case 0:
        field_0x128 = 0;
        field_0x1b4 = true;
        break;
    case 4:
    case 8:
    case 9:
    case 10:
        field_0x128 = 0x10;
        field_0x1a0 = 1;
        break;
    case 2:
        field_0x128 = 0xc;
        SpawnSaveBeforeQuitCASDialog();
        break;
    case 7: {
        bool busy = false;
        if (_globals.IsPlayerInSocialMode(0) || _globals.IsPlayerInSocialMode(1) ||
            (GetSimulator() && GetSimulator()->GetGlobal(0x18)))
            busy = true;
        if (_globals.IsSaveGameEnabled() && !busy) {
            field_0x128 = 0xc;
            SpawnSaveBeforeQuitGameDialog();
        } else {
            field_0x128 = 0xd;
            SpawnNoSaveBeforeQuitDialog();
        }
        break;
    }
    }
    field_0x12c = field_0x128;
    UIDB::UIDBSetInt("MEM_result", 0);
    field_0x14c.assign((const u16 *)"\0");
    for (int j = 0; j < 8; j++)
        field_0x150[j] = field_0x14c;
}

void M2MTarget::SpawnConfirmStartNewGameDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_yesno_loadgame_confirm_newgame_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x1c = 1;
    field_0x20 = 1;
    UIDialog::field_0x4 = 1;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

void M2MTarget::SpawnContinueNoMemCardDialog()
{
    HideDialogInline();
    HideWidget();
    field_0x2c = _globals.GetMemCardString("ps2_yesno_loadgame_continue_nomem_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x1c = 1;
    field_0x20 = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

void M2MTarget::SpawnSaveBeforeQuitCASDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_yesno_savebeforecasexit_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = _globals.GetMemCardString("cancel");
    field_0x1c = 1;
    mNumButtons = 3;
    field_0x20 = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

void M2MTarget::SpawnSaveBeforeQuitGameDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_yesno_savebeforequit_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = _globals.GetMemCardString("cancel");
    field_0x1c = 1;
    mNumButtons = 3;
    field_0x20 = 0;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

void M2MTarget::SpawnNoSaveBeforeQuitDialog()
{
    field_0x2c = _globals.GetMemCardString("ps2_yesno_nosavebeforequit_body");
    field_0x34 = _globals.GetMemCardString("yes");
    field_0x38 = _globals.GetMemCardString("no");
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x1c = 1;
    field_0x20 = 0;
    UIDialog::field_0x4 = 1;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

void M2MTarget::SpawnNoSpaceDialog(NoSpaceType type)
{
    HideDialogInline();
    switch (type) {
    case 0:
        field_0x2c = _globals.GetMemCardString("ps2_ok_nospace_hdd_body");
        break;
    case 1:
        field_0x2c = _globals.GetMemCardString("ps2_boot_nofolders_hdd_body");
        break;
    case 2:
        field_0x2c = _globals.GetMemCardString("ps2_boot_nofiles_hdd_body");
        break;
    }
    field_0x34 = _globals.GetMemCardString("ps2_continue");
    field_0x38 = _globals.GetMemCardString(0);
    field_0x3c = (const u16 *)"\0";
    mNumButtons = 2;
    field_0x1c = 1;
    field_0x20 = 1;
    UIDialog::field_0x4 = 0;
    field_0xc = 0;
    _globals.mG2D->SpawnDialog(this);
}

// Out of the main menu's "load game": the device list when there is a card or a hard disk, and
// the message that there is none when not. The words the widget shows are filled in later.
void M2MTarget::PrepareLoadGame()
{
    field_0x1b4 = true;
    Globs::pNghResFile->FlushAllData();
    _globals.field_0x470 = 0;
    bool card1 = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)0, card1);
    bool card2 = false;
    SimsMemCardWrap::IsCardInSlot((MemoryDevice_t)1, card2);
    bool disk = false;
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDReady())
        disk = true;
    bool device = false;
    if (card1 || card2 || disk)
        device = true;
    if (device) {
        field_0x128 = 10;
        field_0x1a0 = 1;
    } else {
        field_0x128 = 9;
        HideWidgetInline();
    }
}

// Shows the list and tells the movie which of its eight items exist and which is picked.
void M2MTarget::UpdateWidgetState()
{
    switch (field_0x1a0) {
    case 1:
        FillWidget();
        break;
    case 2:
        HideDialogInline();
        mReflow.OpenReflowBlock();
        mReflow.Reflow_Id("M2M");
        mReflow.Reflow_Visibility(true);
        mReflow.Reflow_Alpha(0);
        mReflow.Reflow_Id("M2M_items");
        mReflow.Reflow_Visibility(true);
        mReflow.Reflow_Id("M2M_body");
        mReflow.Reflow_Visibility(true);
        mReflow.SubmitReflowBlock();
        mReflow.OpenTweenBlock("M2M", 250, 0, "show_callback_M2M");
        mReflow.Tween_Alpha(255);
        mReflow.SubmitTweenBlock();
        {
            for (int i = 0; i < mNumItems; i++) {
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id(M2M_itemN_Table[i]);
                mReflow.Reflow_Visibility(true);
                mReflow.SubmitReflowBlock();
            }
        }
        {
            for (int i = mNumItems; i < 8; i++) {
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id(M2M_itemN_Table[i]);
                mReflow.Reflow_Visibility(false);
                mReflow.SubmitReflowBlock();
            }
        }
        ReflowButtonSelection();
        break;
    case 0:
    case 3:
    case 4:
    case 5:
        break;
    }
    field_0x1a4 = field_0x1a0;
    OnWidgetStateChanged(field_0x1a4);
}

// What each widget state starts: a load or a save once a device and a slot are picked, and on
// the way out the next game state. Name ours.
void M2MTarget::OnWidgetStateChanged(int state)
{
    switch (state) {
    case 0:
        switch (field_0x128) {
        case 10:
            if (mPort.mDevice == 0xff || mPort.mSaveNum == 0xff)
                field_0x1a0 = 1;
            else if (!field_0x124)
                field_0x124 = new LoadGameTarget(this, mPort, 7);
            break;
        case 0x10:
            if (mPort.mDevice == 0xff || mPort.mSaveNum == 0xff) {
                field_0x1a0 = 1;
            } else if (!field_0x124) {
                if (field_0x1c4 || field_0x1c8)
                    field_0x124 = new SaveGameTarget(this, mPort, 1);
                else
                    field_0x124 = new SaveGameTarget(this, mPort, 0);
            }
            break;
        case 1:
            ReturnFailureDestinationInline();
            break;
        case 0:
        case 2:
        case 4:
            break;
        }
        break;
    case 1:
        field_0x1a0 = 2;
        break;
    case 2:
        HideDialogInline();
        break;
    case 3:
        HideWidgetInline();
        HideDialogInline();
        switch (mNextState) {
        case 0:
            break;
        case 1:
        case 4:
        case 0x23:
            Globs::pNghResFile->FlushAllData();
        case 7:
        case 10:
        case 0x1a:
        case 0x1d:
        case 0x22:
        case 0x31:
        case 0x33:
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)mNextState);
            break;
        }
        field_0x1a0 = 4;
        break;
    case 4:
        break;
    }
}

// Sizes the box to the body text and the list under it, and places both in the middle.
void M2MTarget::SetupWidgetLayout()
{
    EVec2 centre(320.0f, 224.0f);
    EVec2 size(368.0f, 200.0f);
    EVec2 position(centre.x - size.x * 0.5f, centre.y - size.y * 0.5f);
    SimsAptFreeFunc((void *)GetLocalizable("M2M_body_text"));
    AptParagraph paragraph;
    EVec4 colour(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 origin(0.0f, 0.0f);
    paragraph.Build(origin, size, 12.0f, colour, AptParagraph::kAlignment0, (u16 *)field_0x14c.c_str());
    f32 height = paragraph.GetParagraphHeight();
    size.y = paragraph.GetParagraphHeight();
    if (mNumItems > 0)
        height += mNumItems * 34.0f + 22.0f;
    field_0x198 = (u32)(height + 24.0f);
    field_0x19c = (u32)(height - mNumItems * 34.0f);
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("M2M_swf_container");
    mReflow.Reflow_X(0x68);
    mReflow.Reflow_Y((u32)(224.0f - (field_0x198 + 32.0f) * 0.5f));
    position.y = (224 - field_0x198 / 2) + 12.0f;
    mReflow.Reflow_Id("M2M_body");
    mReflow.Reflow_X((u32)position.x + 16);
    mReflow.Reflow_Y((u32)position.y + 4);
    mReflow.Reflow_W((u32)size.x);
    if (mNumItems > 0) {
        f32 y = position.y + size.y + 16.0f;
        mReflow.Reflow_Id("M2M_items");
        mReflow.Reflow_X((u32)(centre.x - 200.0f - 32.0f + 28.0f));
        mReflow.Reflow_Y((u32)y);
    }
    for (int i = 0; i < mNumItems; i++) {
        mReflow.Reflow_Id(M2M_itemN_Table[i]);
        if (IsItemEnabled(i))
            mReflow.Reflow_Action("Enable");
        else
            mReflow.Reflow_Action("DisableWithError");
    }
    mReflow.SubmitReflowBlock();
}
