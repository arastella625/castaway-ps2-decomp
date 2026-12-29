#include "engine/utility/EVibrate.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EPS2ControllerManager.h"
#include "engine/utility/EController.h"
#include "engine/utility/TextureUtils.h"
#include "engine/utility/PadLibrary.h"


// The time of a motor that runs until it is told to stop. Our name.
#define NO_TIME -3.1415f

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
    mPads[0].mNumActuators = 0;
    mPads[1].mNumActuators = 0;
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

// 4 of 93 words differ: the loop's pointer starts at the first motor and the game's at its
// mSize, 0x14 further, with the three stores' offsets to suit. Tried: the index from each
// field, a reference, a pointer kept or stepped, the motors as an array of int.
#ifdef NON_MATCHING
// Asks the pad for its motors; only a DualShock 2's pair will do.
int EVibrate::PadState::SetUp()
{
    if (scePadGetState(mPort, mSlot) != 6) {
        field_0x30 = 0;
        return 0;
    }
    mNumActuators = scePadInfoAct(mPort, mSlot, -1, 0);
    for (int i = 0; i < mNumActuators && i < 2; i++) {
        (&mMotorOne)[i].mFunction = scePadInfoAct(mPort, mSlot, i, 1);
        (&mMotorOne)[i].mSub = scePadInfoAct(mPort, mSlot, i, 2);
        (&mMotorOne)[i].mSize = scePadInfoAct(mPort, mSlot, i, 3);
    }
    int known = mNumActuators == 2 && mMotorOne.mFunction == 1 && mMotorOne.mSize == 0 && mMotorOne.mSub == 2 &&
                mMotorTwo.mFunction == 1 && mMotorTwo.mSize == 1 && mMotorTwo.mSub == 1;
    if (known) {
        if (scePadSetActAlign(mPort, mSlot, s_u8SysAlign) == 1) {
            field_0x30 = 0;
            return 1;
        }
        return 0;
    }
    field_0x30 = 0;
    return 0;
}
#endif

int EVibrate::PadState::Check()
{
    if (scePadGetReqState(mPort, mSlot) == 0)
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
    mMotorOne.mLevel = 0.0f;
    mMotorOne.mTime = NO_TIME;
    if (_pCtrlMan->GetController(mPort)->IsStable()) {
        if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
            CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    }
}

void EVibrate::PadState::StopMotorTwo()
{
    mActuators[1] = 0;
    mMotorTwo.mLevel = 0.0f;
    mMotorTwo.mTime = NO_TIME;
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
        mMotorOne.mLevel = 0.0f;
        mMotorTwo.mLevel = 0.0f;
        mMotorOne.mTime = NO_TIME;
        mMotorTwo.mTime = NO_TIME;
        if (_pCtrlMan->GetController(mPort)->IsStable()) {
            if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
                CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
        }
    }
}

// Our names, here and below.
static inline void SetTime(EVibrate::PadState::Motor &motor, f32 seconds)
{
    if (seconds != NO_TIME)
        motor.mTime = 0.0f <= seconds ? seconds <? 10.0f : 0.0f;
    else
        motor.mTime = NO_TIME;
}

static inline f32 LimitLevel(f32 level)
{
    return 0.0f <= level ? level <? 1.0f : 0.0f;
}

void EVibrate::PadState::RunMotorOne(f32 level, f32 seconds)
{
    level = LimitLevel(level);
    if (mActuators[0] && level > 0.0f) {
        if (seconds != NO_TIME)
            mMotorOne.mTime = 0.0f <= seconds ? seconds <? 10.0f : 0.0f;
        return;
    }
    mMotorOne.mLevel = level;
    SetTime(mMotorOne, seconds);
    mActuators[0] = level > 0.0f;
    if (_pCtrlMan->GetController(mPort)->IsStable()) {
        if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
            CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    }
}

void EVibrate::PadState::RunMotorTwo(f32 level, f32 seconds)
{
    level = LimitLevel(level);
    if (mMotorTwo.mLevel == level) {
        if (seconds != NO_TIME)
            mMotorTwo.mTime = 0.0f <= seconds ? seconds <? 10.0f : 0.0f;
        return;
    }
    // The motor does not turn below 35.
    f32 speed = level * 220.0f;
    u8 power = level > 0.0f ? (u8)(int)(speed + 35.0f) : (u8)(int)speed;
    // The game's slip: the time given is never kept, and the level only when there is one.
    if (seconds != NO_TIME)
        mMotorTwo.mLevel = level;
    mActuators[1] = power;
    mMotorTwo.mTime = NO_TIME;
    if (_pCtrlMan->GetController(mPort)->IsStable()) {
        if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
            CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
    }
}

void EVibrate::PadState::RunMotors(f32 one, f32 two, f32 secondsOne, f32 secondsTwo)
{
    memset(mActuators, 0, sizeof(mActuators));
    f32 level = 0.0f <= one ? one <? 1.0f : 0.0f;
    mActuators[0] = level > 0.0f;
    mMotorOne.mLevel = level;
    SetTime(mMotorOne, secondsOne);
    level = 0.0f <= two ? two <? 1.0f : 0.0f;
    f32 speed = level * 220.0f;
    u8 power = level > 0.0f ? (u8)(int)(speed + 35.0f) : (u8)(int)speed;
    mActuators[1] = power;
    mMotorTwo.mLevel = level;
    SetTime(mMotorTwo, secondsTwo);
    if (memcmp(mSentActuators, mActuators, sizeof(mActuators)) != 0) {
        if (_pCtrlMan->GetController(mPort)->IsStable()) {
            if (scePadSetActDirect(mPort, mSlot, mActuators) == 1)
                CopyWordsOrBytes(mSentActuators, mActuators, sizeof(mActuators));
        }
    }
}
