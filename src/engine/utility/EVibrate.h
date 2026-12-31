#ifndef ENGINE_UTILITY_EVIBRATE_H
#define ENGINE_UTILITY_EVIBRATE_H

#include "common/types.h"
#include "common/eastl.h"

// Wii: EVibrate, the controller rumble, kept at _globals +0x1C8 on both builds. Layout from
// the PS2 constructor; the Wii clears 0x80 bytes where PS2 clears two fields in each of two
// 0x44-byte pad states. Field names ours.
class EVibrate {
public:
    struct PadState {
        // One motor. The controllers' thread keeps it. The field names are ours.
        struct Motor {
            f32 mTime;  // 0x0  seconds left, at most 10; NO_TIME to run until told to stop
            f32 mLevel; // 0x4  0 to 1
            u8 pad_0x8[4];
            // What the pad says of its motor (scePadInfoAct).
            int mFunction; // 0xc
            int mSub;      // 0x10
            int mSize;     // 0x14
        };

        Motor mMotorOne;       // 0x00
        Motor mMotorTwo;       // 0x18
        int field_0x30;        // 0x30  the motors are set up
        u8 mPort;              // 0x34
        u8 mSlot;              // 0x35
        u8 mNumActuators;      // 0x36
        u8 mActuators[6];      // 0x37  what scePadSetActDirect sends: motor one on or off, motor two's speed
        u8 mSentActuators[6];  // 0x3d  the last that was sent, which Resume sends again

        // The controllers' thread calls these for its messages. Our names.
        int SetUp();  // 0x4599B8
        void Clear(); // 0x463A18
        int Check();  // 0x463AB0
        void Pause(); // 0x463B30
        void Resume(); // 0x463BC0
        void RunMotorOne(f32 level, f32 seconds); // 0x459B38
        void RunMotorTwo(f32 level, f32 seconds); // 0x459D08
        void RunMotors(f32 one, f32 two, f32 secondsOne, f32 secondsTwo); // 0x459ED0
        void StopMotorOne(); // 0x463D50
        void StopMotorTwo(); // 0x463E40
        void StopMotors();   // 0x45A150
    };

    int field_0x0;        // 0x00  a byte on the Wii
    int field_0x4;        // 0x04  a byte on the Wii
    PadState mPads[2];    // 0x08

    // Wii: s_u8SysAlign, the actuator alignment for scePadSetActAlign: motor 0 on byte 0,
    // motor 1 on byte 1, the other four 0xFF (unused).
    static u8 s_u8SysAlign[6]; // 0x50A768

    EVibrate(); // 0x4638E0
    ~EVibrate(); // 0x463950
    // Wii's names.
    bool Enable();                    // 0x459870
    void Disable();                   // 0x463978
    bool TurnOn(u8 pad);            // 0x463980
    // Wii's name; TheSimsEnterMainMenuState::Reset calls it where the Wii does.
    void StopAllVibration(); // 0x463AF0
    // Stops one pad's motors. Name ours.
    bool StopVibration(u8 pad); // 0x463F30
    // Wii's names, by their order. TurnOn and TurnOff only post the work; IsControllerReady asks
    // for a new look when the pad's motors are not set up.
    void TurnOff(u8 pad);           // 0x4639D0
    bool IsControllerReady(u8 pad); // 0x463A20
    void UpdateVibration();  // 0x45A270  Wii's name
    // SAnimator2::playRumble's call: the pad, the two motors and their times.
    bool VibrateAll(u8 pad, f32 low, f32 high, f32 lowTime, f32 highTime); // 0x463C80
    // Two copies, since VibrateAll inlines one and calls the other.
    bool IsPadInvalidInline(u8 pad) { return pad >= 2; }
    bool IsPadInvalid(u8 pad); // 0x349648, our name
    // Whether a pad's motors are set up. Our name; inlined everywhere.
    int IsPadReady(u8 pad) { return IsPadInvalid(pad) ? 0 : mPads[pad].field_0x30; }
};

#endif
