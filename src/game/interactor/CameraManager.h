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
    u8 pad_0x0[0x20];
    f32 mMinZoom;                  // 0x20  Wii +0x24
    f32 mMaxZoom;                  // 0x24  Wii +0x28, what GetMaxZoom returns in the normal mode
    u8 pad_0x28[0x10];
    f32 mMinTilt;                  // 0x38  Wii +0x4C
    f32 mMaxTilt;                  // 0x3c  Wii +0x50
};

class ESimsCam {
public:
    enum CameraMode { };

    // Wii keeps a vptr first, so PS2 = Wii - 4 throughout.
    SimsCameraParameters *mParams; // 0x00  Wii +0x04
    u8 pad_0x4[0x1fc];
    u8 mWindow[0x46c];             // 0x200  an E3DWindow first: GetWin
    EVec3 mUp;                     // 0x66c  Wii +0x670, GetUp and SetUp
    u8 pad_0x678[0x7c];
    int mMode;                     // 0x6f4  a CameraMode, what SetMode takes
    u8 pad_0x6f8[0x4];
    EVec3 mTarget;                 // 0x6fc  Wii +0x700
    f32 mZoom;                     // 0x708  what SetZoom sets
    u8 pad_0x70c[0x4];
    f32 mTilt;                     // 0x710  Wii +0x714, GetTilt and SetTilt

    // Wii: GetTarget, inlined on PS2 (PlaceManipulator::OnStart).
    const EVec3 *GetTarget() const { return &mTarget; }
    class E3DWindow *GetWin() { return (class E3DWindow *)mWindow; } // Wii's name
    f32 GetZoom() const { return mZoom; }
    f32 GetTilt() const { return mTilt; }
    // Wii: SetTilt and SetUp, inlined on PS2 (BlueprintInteractor::ExitBlueprintMode).
    void SetTilt(f32 tilt) { mTilt = tilt; }
    void SetUp(const EVec3 &up) { mUp = up; }
    void SetMode(CameraMode mode);      // 0x3457E8
    void SetZoom(f32 zoom);             // 0x308B58
    float GetCurZoomRatio() const; // 0x308258, 0 to 1
    void ForceTarget(const EVec3 &pos); // 0x345CB8
    void UpdateStaticCamera(const EVec3 &a, const EVec3 &b); // 0x346098
    void CenterOnSelectedSim();         // 0x30C698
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
