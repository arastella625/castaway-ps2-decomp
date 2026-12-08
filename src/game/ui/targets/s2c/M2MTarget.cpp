#include "game/ui/targets/s2c/M2MTarget.h"
#include "common/EGlobal.h"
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
