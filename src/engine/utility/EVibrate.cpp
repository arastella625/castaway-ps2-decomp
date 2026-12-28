#include "engine/utility/EVibrate.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EPS2ControllerManager.h"
#include "engine/utility/EController.h"
#include "engine/utility/TextureUtils.h"

// The pad library.
extern "C" {
int scePadGetState(int port, int slot);                        // 0x479C60
int scePadSetActDirect(int port, int slot, const u8 *data);    // 0x479FD0
}

// Wii: EVibrate's methods (engine/utility). The constructor and StopAllVibration so far.

EVibrate::EVibrate()
{
    field_0x0 = 0;
    field_0x4 = 0;
    memset(s_u8SysAlign, 0xFF, 6);
    s_u8SysAlign[0] = 0;
    s_u8SysAlign[1] = 1;
    mPads[0].field_0x30 = 0;
    mPads[1].field_0x30 = 0;
    mPads[0].field_0x36 = 0;
    mPads[1].field_0x36 = 0;
}

void EVibrate::StopAllVibration()
{
    if (field_0x0) {
        StopVibration(0);
        StopVibration(1);
    }
}

bool EVibrate::VibrateAll(u8 pad, f32 low, f32 high, f32 lowTime, f32 highTime)
{
    if (!field_0x0 || IsPadInvalidInline(pad) || !IsPadReady(pad))
        return false;
    g_controllerManager.RunMotors(&mPads[pad], low, high, lowTime, highTime);
    return true;
}

bool EVibrate::IsPadInvalid(u8 pad)
{
    return pad >= 2;
}

bool EVibrate::TurnOn(u8 pad)
{
    if (IsPadInvalidInline(pad) || !field_0x0)
        return false;
    g_controllerManager.SetUpMotors(&mPads[pad]);
    return false;
}

void EVibrate::TurnOff(u8 pad)
{
    if (!IsPadInvalidInline(pad))
        g_controllerManager.ClearMotors(&mPads[pad]);
}

void EVibrate::PadState::Clear()
{
    field_0x30 = 0;
}

bool EVibrate::IsControllerReady(u8 pad)
{
    if (IsPadInvalidInline(pad) || !field_0x0)
        return false;
    if (IsPadReady(pad))
        return true;
    g_controllerManager.CheckMotors(&mPads[pad]);
    return false;
}

bool EVibrate::StopVibration(u8 pad)
{
    if (!field_0x0 || IsPadInvalidInline(pad) || !IsPadReady(pad))
        return false;
    g_controllerManager.StopMotors(&mPads[pad]);
    return true;
}

int EVibrate::PadState::Check()
{
    if (scePadGetState(mPort, mSlot) == 0)
        field_0x30 = 1;
    else
        field_0x30 = 0;
    return field_0x30;
}

void EVibrate::PadState::Pause()
{
    CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    mActuators[0] = 0;
    mActuators[1] = 0;
    scePadSetActDirect(mPort, mSlot, mActuators);
}

void EVibrate::PadState::Resume()
{
    if (scePadSetActDirect(mPort, mSlot, mSentActuators) == 1)
        CopyWordsOrBytes(mActuators, mSentActuators, sizeof(mActuators));
}

void EVibrate::PadState::StopMotorOne()
{
    mActuators[0] = 0;
    mMotorOne.field_0x4 = 0;
    mMotorOne.field_0x0 = -3.1415f;
    if (_pCtrlMan->GetController(mPort)->IsStable()) {
        if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
            CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    }
}

void EVibrate::PadState::StopMotorTwo()
{
    mActuators[1] = 0;
    mMotorTwo.field_0x4 = 0;
    mMotorTwo.field_0x0 = -3.1415f;
    if (_pCtrlMan->GetController(mPort)->IsStable()) {
        if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
            CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    }
}

void EVibrate::PadState::StopMotors()
{
    u8 stopped[6];
    memset(stopped, 0, sizeof(stopped));
    if (memcmp(mActuators, stopped, sizeof(stopped)) != 0) {
        mActuators[0] = 0;
        mActuators[1] = 0;
        mMotorOne.field_0x4 = 0;
        mMotorTwo.field_0x4 = 0;
        mMotorOne.field_0x0 = -3.1415f;
        mMotorTwo.field_0x0 = -3.1415f;
        if (_pCtrlMan->GetController(mPort)->IsStable()) {
            if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
                CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
        }
    }
}
