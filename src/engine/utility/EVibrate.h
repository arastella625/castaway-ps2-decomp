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
        u8 pad_0x0[0x30];
        int field_0x30; // 0x30
        u8 pad_0x34[0x2];
        u8 field_0x36;  // 0x36
        u8 pad_0x37[0xd];
    };

    int field_0x0;        // 0x00  a byte on the Wii
    int field_0x4;        // 0x04  a byte on the Wii
    PadState mPads[2];    // 0x08

    // Wii: s_u8SysAlign, the actuator alignment for scePadSetActAlign: motor 0 on byte 0,
    // motor 1 on byte 1, the other four 0xFF (unused).
    static u8 s_u8SysAlign[6]; // 0x50A768

    EVibrate(); // 0x4638E0
    // Wii's name; TheSimsEnterMainMenuState::Reset calls it where the Wii does.
    void StopAllVibration(); // 0x463AF0
    // Stops one pad's motors. Name ours.
    void StopVibration(u8 pad); // 0x463F30
    // SAnimator2::playRumble's call: the pad, the two motors and their times.
    bool VibrateAll(u8 pad, f32 low, f32 high, f32 lowTime, f32 highTime); // 0x463C80
    // Two copies, since VibrateAll inlines one and calls the other.
    bool IsPadInvalidInline(u8 pad) { return pad >= 2; }
    bool IsPadInvalid(u8 pad); // 0x349648, our name
    // Whether a pad's motors are set up. Our name; inlined everywhere.
    int IsPadReady(u8 pad) { return IsPadInvalid(pad) ? 0 : mPads[pad].field_0x30; }
};

// The object at 0x594DF8 that runs the motors' times. All its names are ours.
class EVibrateTimer {
public:
    void Start(EVibrate::PadState *pad, f32 low, f32 high, f32 lowTime, f32 highTime); // 0x418208
};
extern EVibrateTimer g_vibrateTimer; // 0x594DF8

#endif
