#ifndef GAME_INTERACTOR_CAMERAMANAGER_H
#define GAME_INTERACTOR_CAMERAMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: ESimsCam's static control parameters. SimInteractor::ResetSnapTimer reads the float
// at +0x50, the offset the Wii build uses, which puts the PS2 block at 0x51397C.
struct ESimsCamControlParms {
    u8 pad_0x0[0x50];
    f32 mSnapTime;   // 0x50
};

// Wii: ESimsCam, the live-mode camera. Only what the interactors use is declared.
// Wii: SimsCameraParameters, the camera's tuning. Wii keeps a vptr first, so PS2 = Wii - 4.
struct SimsCameraParameters {
    u8 pad_0x0[0x24];
    f32 mMaxZoom;                  // 0x24  Wii +0x28, what GetMaxZoom returns in the normal mode
};

class ESimsCam {
public:
    enum CameraMode { };

    // Wii keeps a vptr first, so PS2 = Wii - 4 throughout.
    SimsCameraParameters *mParams; // 0x00  Wii +0x04
    u8 pad_0x4[0x668];
    EVec3 mUp;                     // 0x66c  Wii +0x670, GetUp and SetUp
    u8 pad_0x678[0x84];
    EVec3 mTarget;                 // 0x6fc  Wii +0x700
    u8 pad_0x708[0x8];
    f32 mTilt;                     // 0x710  Wii +0x714, GetTilt and SetTilt

    // Wii: GetTarget, inlined on PS2 (PlaceManipulator::OnStart).
    const EVec3 *GetTarget() const { return &mTarget; }
    // Wii: SetTilt and SetUp, inlined on PS2 (BlueprintInteractor::ExitBlueprintMode).
    void SetTilt(f32 tilt) { mTilt = tilt; }
    void SetUp(const EVec3 &up) { mUp = up; }
    void SetMode(CameraMode mode);      // 0x3457E8
    void SetZoom(f32 zoom);             // 0x308B58
    float GetCurZoomRatio() const; // 0x308258, 0 to 1
    void ForceTarget(const EVec3 &pos); // 0x345CB8
    int ClearControllerFilterId();      // 0x3460E0  clears the word at +0x6E4, returns 1

    static ESimsCamControlParms s_newControlParms;
};

// Wii: CameraManager.
class CameraManager {
public:
    static CameraManager *GetSingleton(); // 0x346710
    ESimsCam *GetCamera() const;          // 0x346758
};

// Wii: BlendFloat(t, a, b); inlined on PS2.
inline float BlendFloat(float t, float a, float b)
{
    return t * (b - a) + a;
}

#endif
