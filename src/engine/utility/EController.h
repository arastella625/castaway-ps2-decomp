#ifndef ENGINE_UTILITY_ECONTROLLER_H
#define ENGINE_UTILITY_ECONTROLLER_H

#include "common/types.h"

#pragma interface

// One bit of mToggled or mChanged. Our names.
inline bool TestBit(u32 bits, int bit)
{
    bool set;
    if (bits & (1 << bit))
        set = true;
    else
        set = false;
    return set;
}

inline void SetBit(u32 &bits, int bit, bool on)
{
    if (on)
        bits |= 1 << bit;
    else
        bits &= ~(1 << bit);
}

// Wii: EControllerData, a pad's state for one frame. The "last" word of each pair is what Reset
// saves before the next frame. The sticks are [stick][axis], axis 0 horizontal. The Wii keeps
// mStickCrossed as bytes.
class EControllerData {
public:
    u32 mButtons;                // 0x00  as read from the pad
    u32 mLastButtons;            // 0x04
    u32 mDown;                   // 0x08  Wii: GetBtnDownMask reads it
    u32 mLastDown;               // 0x0C
    u32 mUp;                     // 0x10  GetBtnUpMask. ~0 after a clear that drops held buttons
    u32 mLastUp;                 // 0x14
    u32 mPressed;                // 0x18  GetBtnPressedMask
    u32 mLastPressed;            // 0x1C
    u32 mReleased;               // 0x20  GetBtnReleasedMask
    u32 mLastReleased;           // 0x24
    f32 mStick[2][2];            // 0x28
    f32 mLastStick[2][2];        // 0x38
    f32 mStickMove[2][2];        // 0x48  mStick less mLastStick
    f32 mLastStickMove[2][2];    // 0x58
    int mStickCrossed[2][2];     // 0x68  the stick reached or passed its centre
    int mConsumed;               // 0x78  a caller of GetBtnResult took this frame's press
    u32 mToggled;                // 0x7C  one bit per button: its state at the first change
    u32 mChanged;                // 0x80  one bit per button: it changed since the last Reset

    EControllerData() { Clear(true); }
    EControllerData &operator=(const EControllerData &other); // 0x458EC8

    void Clear(bool keepHeld); // 0x458CF0
    void Reset(bool keepHeld); // 0x458DB8
};

// Wii: EBtnToCmdAssoc, one entry of a controller's sorted command table: a command and the
// buttons that trigger it. A command can have several entries.
struct EBtnToCmdAssoc {
    u32 mCmd;     // 0x0
    u32 mButtons; // 0x4

    // qsort's comparison, by command.
    static int CompareControllerCommands(const void *a, const void *b); // 0x4622E8
    // bsearch's comparison: the command against the key.
    static int CompareControllerCommandToKey(const void *a, const void *b);
};

// Wii: EControllerFilter, a layer that hides some buttons from the layers below it. The
// filters are kept sorted by priority.
struct EControllerFilter {
    u32 mId;         // 0x0: 0 for none
    u32 mPriority;   // 0x4
    u32 mButtonMask; // 0x8

    EControllerFilter() : mId(0), mPriority(0), mButtonMask(0) {}
};

// The motors' levels and the seconds left on each, saved as one by PauseMotors. Our name.
struct EControllerMotors {
    f32 mLevelOne; // 0x0
    f32 mLevelTwo; // 0x4
    f32 mTimeOne;  // 0x8
    f32 mTimeTwo;  // 0xC
};

// Wii: EController, one pad's commands and the filters that hide them from lower layers.
// The Wii offsets are 4 higher up to the filters: its vptr is at +0, PS2's follows the fields.
// game/simulator/core2/cSimulator.cpp has its own view of the class from before this header.
class EController {
public:
    int mIndex;                          // 0x00  counts up from 0
    int mStatus;                         // 0x04  bit 1: stable (IsStable); bit 0 unknown
    int mNumFilters;                     // 0x08  the index of the top filter, -1 for none
    EControllerFilter mFilters[32];      // 0x0C
    int mSwapAxes[2];                    // 0x18C one per stick
    int mStickScale[2][2];               // 0x194 1 from the constructor
    EBtnToCmdAssoc *mCmdTable;           // 0x1A4 sorted by command
    int mCmdTableSize;                   // 0x1A8
    u32 field_0x1ac;                     // 0x1AC
    u32 field_0x1b0;                     // 0x1B0
    u32 mRepeated;                       // 0x1B4 presses and auto-repeats: GetBtnRepeatMask
    u8 mRepeatCount[32];                 // 0x1B8 frames to each button's next repeat
    u8 mRepeatDelay;                     // 0x1D8 frames before the first repeat: 10
    u8 mRepeatInterval;                  // 0x1D9 frames between repeats: 3
    EControllerMotors mMotors;           // 0x1DC
    EControllerMotors mPausedMotors;     // 0x1EC
    EControllerData *mNextData;          // 0x1FC the state being gathered
    EControllerData *mData;              // 0x200 the state this frame's callers read
    bool mVibrationOn;                   // 0x204

    EController();                                               // 0x459008
    virtual ~EController();                                      // 0x462158
    virtual int GetStatus();                                     // 0x462130
    virtual bool IsStable();                                     // 0x462138
    virtual bool HasVibration() const;                           // 0x462388
    virtual bool VibrateMotorOne(f32 level);                     // 0x4623E0
    virtual bool VibrateMotorOne(f32 level, f32 seconds);        // 0x462440
    virtual bool VibrateMotorTwo(f32 level);                     // 0x462488
    virtual bool VibrateMotorTwo(f32 level, f32 seconds);        // 0x4624E8
    virtual bool VibrateAll(f32 one, f32 two);                   // 0x462530
    virtual bool VibrateAll(f32 one, f32 two, f32 secondsOne, f32 secondsTwo); // 0x4625A0
    virtual bool StopMotorOne();                                 // 0x462628
    virtual bool StopMotorOne(f32 seconds);                      // 0x462678
    virtual bool StopMotorTwo();                                 // 0x462688
    virtual bool StopMotorTwo(f32 seconds);                      // 0x4626D8
    virtual bool StopVibration();                                // 0x4626E8
    virtual bool UpdateVibration();                              // 0x462750
    virtual bool IsMotorOneActive() const;                       // 0x462390
    virtual bool IsMotorTwoActive() const;                       // 0x4623B8
    virtual void PauseMotors();                                  // 0x462810
    virtual void ResumeMotors();                                 // 0x462858
    virtual void Flush();                                        // 0x462360
    virtual void Update();                                       // 0x4621D0

    bool IsInUse();                                       // 0x459150
    void UpdateButtonData(u32 buttons);                   // 0x4592C0
    void ResetData(bool keepHeld);                        // 0x462898  our name
    void UpdateAutoRepeat();                              // 0x462230
    void ClearAllData();                                  // 0x4622B8
    void SetCommandMap(EBtnToCmdAssoc *table, int count); // 0x462310
    void UpdateStickData(int stick, int axis, f32 value); // 0x4628B8
    f32 GetStick(int stick, int axis, u32 handle);        // 0x4629A8
    f32 GetLastStick(int stick, int axis, u32 handle);    // 0x462A58

    // A filter at a priority; returns its handle, 0 when none was free.
    u32 AddFilter(u32 buttonMask, const char *name, int priority); // 0x462CF0
    void RemoveFilter(u32 handle);                        // 0x462E08
    void AddCmdToFilter(u32 handle, u32 cmd);             // 0x462EE8
    // Wii's names; SocialModeInteractor::OnStart calls both at the same places.
    void RemoveCmdFromFilter(u32 handle, u32 cmd);        // 0x462F38
    void AddBtnToFilter(u32 handle, u32 buttons);
    void RemoveBtnFromFilter(u32 handle, u32 buttons);    // 0x462FD0
    u32 GetCmdButtonMask(u32 cmd);
    int GetFilterIndex(u32 handle);
    inline int GetFilterIndexInline(u32 handle); // its body, which other functions inline
    u32 GetBtnDownMask(u32 handle);                       // 0x4631D0
    u32 GetBtnPressedMask(u32 handle);                    // 0x463330  Wii's name, by GetCmdPressed
    u32 GetBtnUpMask(u32 handle);                         // 0x463280
    u32 GetBtnReleasedMask(u32 handle);                   // 0x4633E0
    u32 GetBtnRepeatMask(u32 handle);                     // 0x463490
    // Every button the filters above this one hide; handle 0xFFFFFFFF is never hidden.
    u32 GetFilterMask(u32 handle);                        // 0x463140
    inline u32 GetFilterMaskInline(u32 handle); // its body, which other functions inline
    bool StickMoved(int stick, f32 distance, u32 filter); // 0x4593E8  Wii's name
    bool GetBtnResult(u32 buttons, bool consume, u32 mask); // 0x462B08  all of the buttons
    int GetBtnResultAny(u32 buttons, bool a, u32 mask);   // 0x462B48
    int GetCmdResult(u32 cmd, u32 a, u32 b, bool c);      // 0x462BB8

    EBtnToCmdAssoc *FindFirstCmd(u32 cmd);

    // The other axis when the stick's are swapped. Our name.
    int GetSourceAxis(int stick, int axis)
    {
        int source = axis;
        if (mSwapAxes[stick]) {
            if (axis == 0)
                source = 1;
            else
                source = 0;
        }
        return source;
    }

    // Any button down, newly pressed or newly released. Our name: IsInUse inlines it.
    bool IsAnyButtonActive()
    {
        bool result = false;
        if (GetBtnResultAny(GetBtnDownMask(0xFFFFFFFF), false, 0xFFFFFFFF)
            || GetBtnResultAny(GetBtnPressedMask(0xFFFFFFFF), false, 0xFFFFFFFF)
            || GetBtnResultAny(GetBtnReleasedMask(0xFFFFFFFF), false, 0xFFFFFFFF))
            result = true;
        return result;
    }

    // Wii keeps GetCmdDown as a function (in game/cas); PS2 inlines it
    // (NumericalInputSpinner::Update). The Wii calls GetBtnDownMask twice.
    int GetCmdDown(u32 cmd, u32 handle)
    {
        return GetCmdResult(cmd, GetBtnDownMask(handle), GetBtnDownMask(handle), false);
    }
    // GetCmdDown's twin for a new press (TheSimsSimsIntroMovieState::Update).
    int GetCmdPressed(u32 cmd, u32 handle)
    {
        u32 pressed = GetBtnPressedMask(handle);
        return GetCmdResult(cmd, pressed, GetBtnDownMask(handle), false);
    }
    // Wii's names; InteractorInputManager::InstanceData::Update has both inline.
    int GetCmdReleased(u32 cmd, u32 handle)
    {
        u32 released = GetBtnReleasedMask(handle);
        return GetCmdResult(cmd, released, GetBtnUpMask(handle), false);
    }
    int GetCmdRepeat(u32 cmd, u32 handle)
    {
        u32 repeated = GetBtnRepeatMask(handle);
        return GetCmdResult(cmd, repeated, GetBtnDownMask(handle), false);
    }
};

#endif
