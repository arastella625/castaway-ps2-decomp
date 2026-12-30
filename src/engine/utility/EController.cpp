#include "engine/utility/EController.h"
#include "common/StringFunctions.h"

#pragma implementation "engine/utility/EController.h"

// How many pads the constructor has numbered, and the retrace count at the first pad's last
// update. Our names.
extern int gNumControllers;         // 0x50A760
extern u32 gControllerRetraceCount; // 0x49FE58
// Wii: _retracecount, the video frames shown since the start (EEngine::PreFrameUpdate).
extern u32 _retracecount; // 0x49FDBC
// Wii: _dt, the seconds since the last frame.
extern f32 _dt; // 0x49FDC4
// Not GCC's built-in: the game calls the function.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

EController::EController() : mIndex(gNumControllers++), mStatus(0), mNumFilters(-1)
{
    int i;

    mCmdTable = 0;
    mCmdTableSize = 0;
    field_0x1ac = 0;
    field_0x1b0 = 0;
    mRepeated = 0;
    mNextData = 0;
    mData = 0;
    mRepeatDelay = 10;
    mRepeatInterval = 3;
    mVibrationOn = true;
    mNextData = new EControllerData;
    mData = new EControllerData;
    for (i = 0; i < 2; i++) {
        mSwapAxes[i] = 0;
        mStickScale[i][1] = 1;
        mStickScale[i][0] = 1;
    }
    for (i = 0; i < 32; i++)
        mRepeatCount[i] = mRepeatDelay;
}

EController::~EController()
{
    if (mNextData) {
        delete mNextData;
        mNextData = 0;
    }
    if (mData) {
        delete mData;
        mData = 0;
    }
}

int EController::GetStatus()
{
    return mStatus;
}

bool EController::IsStable()
{
    return (mStatus >> 1) & 1;
}

// Any button down, pressed or released, or a stick off its centre, whatever the filters say.
bool EController::IsInUse()
{
    bool button = IsAnyButtonActive();
    bool result = false;
    if (button || GetStick(0, 0, 0xFFFFFFFF) != 0.0f
        || GetStick(0, 1, 0xFFFFFFFF) != 0.0f || GetStick(1, 0, 0xFFFFFFFF) != 0.0f
        || GetStick(1, 1, 0xFFFFFFFF) != 0.0f)
        result = true;
    return result;
}

// Only a button's first change since the last Reset is kept in mToggled.
void EController::UpdateButtonData(u32 buttons)
{
    mNextData->mLastButtons = mNextData->mButtons;
    mNextData->mButtons = buttons;
    u32 released = mNextData->mLastButtons & ~mNextData->mButtons;
    u32 pressed = mNextData->mButtons & ~mNextData->mLastButtons;
    for (int i = 0; i < 32; i++) {
        if (!TestBit(mNextData->mChanged, i)) {
            u32 down = pressed & (1 << i);
            u32 up = released & (1 << i);
            if (down && !up) {
                mNextData->mToggled |= 1 << i;
                mNextData->mChanged |= 1 << i;
            } else if (up && !down) {
                mNextData->mToggled &= ~(1 << i);
                mNextData->mChanged |= 1 << i;
            }
        }
    }
    mNextData->mDown |= mNextData->mButtons;
    mNextData->mUp |= ~mNextData->mButtons;
    mNextData->mReleased |= released;
    mNextData->mPressed |= pressed;
}

void EController::Update()
{
    if (mIndex == 0)
        gControllerRetraceCount = _retracecount;
    mData->Reset(false);
    *mData = *mNextData;
    UpdateAutoRepeat();
}

void EController::UpdateAutoRepeat()
{
    mRepeated = mData->mPressed;
    for (int i = 0; i < 32; i++) {
        if (!(mData->mPressed & (1 << i)) && (mData->mDown & (1 << i))) {
            if (--mRepeatCount[i] == 0) {
                mRepeated |= 1 << i;
                mRepeatCount[i] = mRepeatInterval;
            }
        } else {
            mRepeatCount[i] = mRepeatDelay;
        }
    }
}

void EController::ResetData(bool keepHeld)
{
    mNextData->Reset(keepHeld);
}

void EController::ClearAllData()
{
    mNextData->Clear((mStatus >> 1) & 1);
}

int EBtnToCmdAssoc::CompareControllerCommands(const void *a, const void *b)
{
    u32 first = ((const EBtnToCmdAssoc *)a)->mCmd;
    u32 second = ((const EBtnToCmdAssoc *)b)->mCmd;
    if (first < second)
        return -1;
    return first > second;
}

void EController::SetCommandMap(EBtnToCmdAssoc *table, int count)
{
    mCmdTable = table;
    mCmdTableSize = count;
    qsort(mCmdTable, mCmdTableSize, sizeof(EBtnToCmdAssoc),
          EBtnToCmdAssoc::CompareControllerCommands);
}

void EController::Flush()
{
    mData->mReleased = 0;
    mData->mPressed = 0;
    mNextData->mReleased = 0;
    mNextData->mPressed = 0;
}

bool EController::HasVibration() const
{
    return false;
}

bool EController::IsMotorOneActive() const
{
    return mMotors.mLevelOne > 0.0f;
}

bool EController::IsMotorTwoActive() const
{
    return mMotors.mLevelTwo > 0.0f;
}

bool EController::VibrateMotorOne(f32 level)
{
    if (!IsStable() || !mVibrationOn)
        return false;
    mMotors.mLevelOne = level;
    return true;
}

bool EController::VibrateMotorOne(f32 level, f32 seconds)
{
    if (!mVibrationOn)
        return false;
    mMotors.mTimeOne = seconds;
    return VibrateMotorOne(level);
}

bool EController::VibrateMotorTwo(f32 level)
{
    if (!IsStable() || !mVibrationOn)
        return false;
    mMotors.mLevelTwo = level;
    return true;
}

bool EController::VibrateMotorTwo(f32 level, f32 seconds)
{
    if (!mVibrationOn)
        return false;
    mMotors.mTimeTwo = seconds;
    return VibrateMotorTwo(level);
}

bool EController::VibrateAll(f32 one, f32 two)
{
    return VibrateMotorOne(one) && VibrateMotorTwo(two);
}

bool EController::VibrateAll(f32 one, f32 two, f32 secondsOne, f32 secondsTwo)
{
    return VibrateMotorOne(one, secondsOne) && VibrateMotorTwo(two, secondsTwo);
}

bool EController::StopMotorOne()
{
    if (!IsStable())
        return false;
    mMotors.mTimeOne = 0.0f;
    mMotors.mLevelOne = 0.0f;
    return true;
}

bool EController::StopMotorOne(f32 seconds)
{
    mMotors.mTimeOne = seconds;
    return true;
}

bool EController::StopMotorTwo()
{
    if (!IsStable())
        return false;
    mMotors.mTimeTwo = 0.0f;
    mMotors.mLevelTwo = 0.0f;
    return true;
}

bool EController::StopMotorTwo(f32 seconds)
{
    mMotors.mTimeTwo = seconds;
    return true;
}

bool EController::StopVibration()
{
    return StopMotorOne() && StopMotorTwo();
}

bool EController::UpdateVibration()
{
    if (mMotors.mTimeOne != 0.0f) {
        mMotors.mTimeOne -= _dt;
        if (mMotors.mTimeOne <= 0.0f) {
            mMotors.mTimeOne = 0.0f;
            StopMotorOne();
        }
    }
    if (mMotors.mTimeTwo != 0.0f) {
        mMotors.mTimeTwo -= _dt;
        if (mMotors.mTimeTwo <= 0.0f) {
            mMotors.mTimeTwo = 0.0f;
            StopMotorTwo();
        }
    }
    return true;
}

void EController::PauseMotors()
{
    mPausedMotors = mMotors;
    StopVibration();
}

void EController::ResumeMotors()
{
    VibrateAll(mPausedMotors.mLevelOne, mPausedMotors.mLevelTwo, mPausedMotors.mTimeOne,
               mPausedMotors.mTimeTwo);
}

// Keeps the reading furthest from the last frame's.
void EController::UpdateStickData(int stick, int axis, f32 value)
{
    if (CallFabsf(mNextData->mStick[stick][axis] - mNextData->mLastStick[stick][axis])
        < CallFabsf(value - mNextData->mLastStick[stick][axis])) {
        mNextData->mStick[stick][axis] = value;
        mNextData->mStickMove[stick][axis] = value - mNextData->mLastStick[stick][axis];
    }
    if (mNextData->mLastStick[stick][axis] * value <= 0.0f)
        mNextData->mStickCrossed[stick][axis] = 1;
}

// Four bits of the filter mask stand for each stick's directions.
f32 EController::GetStick(int stick, int axis, u32 handle)
{
    u32 mask = GetFilterMask(handle);
    if (stick == 0) {
        if (mask & 0xF0000)
            return 0.0f;
    } else if (stick == 1) {
        if (mask & 0xF00000)
            return 0.0f;
    }
    int source = GetSourceAxis(stick, axis);
    return mStickScale[stick][source] * mData->mStick[stick][source];
}

f32 EController::GetLastStick(int stick, int axis, u32 handle)
{
    u32 mask = GetFilterMask(handle);
    if (stick == 0) {
        if (mask & 0xF0000)
            return 0.0f;
    } else if (stick == 1) {
        if (mask & 0xF00000)
            return 0.0f;
    }
    int source = GetSourceAxis(stick, axis);
    return mStickScale[stick][source] * mData->mLastStick[stick][source];
}

bool EController::GetBtnResult(u32 buttons, bool consume, u32 mask)
{
    if ((buttons & mask) == mask) {
        if (!consume)
            return true;
        if (!mData->mConsumed) {
            mData->mConsumed = 1;
            return true;
        }
    }
    return false;
}

int EController::GetBtnResultAny(u32 buttons, bool consume, u32 mask)
{
    if (buttons & mask) {
        if (!consume)
            return true;
        if (!mData->mConsumed) {
            mData->mConsumed = 1;
            return true;
        }
    }
    return false;
}

// The entry lookup GetCmdButtonMask and GetCmdResult share: bsearch finds one entry for the
// command, then the walk goes back to the first. Our name.
inline EBtnToCmdAssoc *EController::FindFirstCmd(u32 cmd)
{
    u32 key = cmd;
    if (cmd) {
        EBtnToCmdAssoc *entry = (EBtnToCmdAssoc *)bsearch(
            &key, mCmdTable, mCmdTableSize, sizeof(EBtnToCmdAssoc),
            EBtnToCmdAssoc::CompareControllerCommandToKey);
        if (entry) {
            while (entry != mCmdTable && entry[-1].mCmd == key)
                entry--;
        }
        return entry;
    }
    return 0;
}

// True when every button of one of the command's entries is down and one of them is new.
int EController::GetCmdResult(u32 cmd, u32 active, u32 down, bool consume)
{
    if (consume && mData->mConsumed)
        return false;
    EBtnToCmdAssoc *entry = FindFirstCmd(cmd);
    while (entry && entry->mCmd == cmd) {
        if ((active & entry->mButtons) && (down & entry->mButtons) == entry->mButtons) {
            if (consume)
                mData->mConsumed = 1;
            return true;
        }
        entry++;
    }
    return false;
}

int EBtnToCmdAssoc::CompareControllerCommandToKey(const void *a, const void *b)
{
    u32 cmd = *(const u32 *)a;
    u32 key = *(const u32 *)b;
    if (cmd < key)
        return -1;
    return cmd > key;
}

// Inserts the filter above every filter of a higher priority. The name is for debugging and
// unused.
// The last handle AddFilter gave out. Wii: AddFilter's static local lastfilterId; here a global
// with our name, so the rebuild can place it (as MODTarget does).
extern u32 gControllerLastFilterId; // 0x4A4198

u32 EController::AddFilter(u32 buttonMask, const char *name, int priority)
{
    mData->Clear((mStatus >> 1) & 1);
    if (mNumFilters < 31) {
        int i = mNumFilters;
        // Through a local: incrementing the static in place keeps its address in a register.
        u32 id = ++gControllerLastFilterId;
        while (priority < mFilters[i].mPriority && i >= 0) {
            mFilters[i + 1] = mFilters[i];
            i--;
        }
        mFilters[i + 1].mId = id;
        mFilters[i + 1].mButtonMask = buttonMask;
        mFilters[i + 1].mPriority = priority;
        mNumFilters++;
        return id;
    }
    return 0;
}

void EController::RemoveFilter(u32 handle)
{
    mData->Clear((mStatus >> 1) & 1);
    int i = GetFilterIndex(handle);
    if (i >= 0) {
        for (; i < mNumFilters; i++)
            mFilters[i] = mFilters[i + 1];
        mFilters[i].mId = 0;
        mFilters[i].mButtonMask = 0;
        mFilters[i].mPriority = 0;
        mNumFilters--;
    }
}

void EController::AddCmdToFilter(u32 handle, u32 cmd)
{
    AddBtnToFilter(handle, GetCmdButtonMask(cmd));
}

void EController::RemoveCmdFromFilter(u32 handle, u32 cmd)
{
    RemoveBtnFromFilter(handle, GetCmdButtonMask(cmd));
}

void EController::AddBtnToFilter(u32 handle, u32 buttons)
{
    int i = GetFilterIndex(handle);
    if (i >= 0)
        mFilters[i].mButtonMask |= buttons;
}

void EController::RemoveBtnFromFilter(u32 handle, u32 buttons)
{
    int i = GetFilterIndex(handle);
    if (i >= 0)
        mFilters[i].mButtonMask &= ~buttons;
}

// Every button any entry for the command uses: bsearch finds one entry, then the walk goes
// back to the first and ORs forward.
u32 EController::GetCmdButtonMask(u32 cmd)
{
    u32 mask = 0;
    u32 key = cmd;
    EBtnToCmdAssoc *entry;
    if (cmd) {
        entry = (EBtnToCmdAssoc *)bsearch(&key, mCmdTable, mCmdTableSize, sizeof(EBtnToCmdAssoc),
                                          EBtnToCmdAssoc::CompareControllerCommandToKey);
        if (entry) {
            while (entry != mCmdTable && entry[-1].mCmd == key)
                entry--;
        }
    } else {
        entry = 0;
    }
    while (entry && entry->mCmd == cmd) {
        mask |= entry->mButtons;
        entry++;
    }
    return mask;
}

// Searches from the top, starting one past the last filter as the Wii does.
inline int EController::GetFilterIndexInline(u32 handle)
{
    if (handle) {
        for (int i = mNumFilters; i >= 0; i--) {
            if (mFilters[i].mId == handle)
                return i;
        }
    }
    return -1;
}

int EController::GetFilterIndex(u32 handle)
{
    return GetFilterIndexInline(handle);
}

inline u32 EController::GetFilterMaskInline(u32 handle)
{
    u32 mask = 0;
    if (handle == 0xFFFFFFFF)
        return 0;
    for (int i = GetFilterIndexInline(handle) + 1; i <= mNumFilters; i++)
        mask |= mFilters[i].mButtonMask;
    return mask;
}

u32 EController::GetFilterMask(u32 handle)
{
    return GetFilterMaskInline(handle);
}

u32 EController::GetBtnDownMask(u32 handle)
{
    return mData->mDown & ~GetFilterMaskInline(handle);
}

u32 EController::GetBtnUpMask(u32 handle)
{
    return mData->mUp & ~GetFilterMaskInline(handle);
}

u32 EController::GetBtnPressedMask(u32 handle)
{
    return mData->mPressed & ~GetFilterMaskInline(handle);
}

u32 EController::GetBtnReleasedMask(u32 handle)
{
    return mData->mReleased & ~GetFilterMaskInline(handle);
}

u32 EController::GetBtnRepeatMask(u32 handle)
{
    return mRepeated & ~GetFilterMaskInline(handle);
}
