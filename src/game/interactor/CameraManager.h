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
class ESimsCam {
public:
    u8 pad_0x0[0x6fc];
    EVec3 mTarget;                 // 0x6fc  Wii +0x700

    // Wii: GetTarget, inlined on PS2 (PlaceManipulator::OnStart).
    const EVec3 *GetTarget() const { return &mTarget; }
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
