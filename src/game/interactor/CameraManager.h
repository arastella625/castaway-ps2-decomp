#ifndef GAME_INTERACTOR_CAMERAMANAGER_H
#define GAME_INTERACTOR_CAMERAMANAGER_H

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"

extern "C" void *memset(void *to, int value, unsigned int size);

// EMat4's copy constructor, four quadwords (0x11D0B8). Not declared in EMat4 itself, where it
// would change how every other file copies one.
extern "C" EMat4 *CopyMat4(EMat4 *to, const EMat4 &from) __asm__("__5EMat4RC5EMat4");

// The two fields of the window EGlobal::GetWin returns that GetPositionAlongCamZ reads: the
// camera's matrix, whose third row is the view direction reversed, and its position. Names ours.
struct CameraWindow {
    u8 pad_0x0[0xe0];
    EMat4 mCameraMat;     // 0x0e0  Wii +0x0e8
    u8 pad_0x120[0x160];
    EVec3 mCameraPos;     // 0x280  Wii +0x288
};


// Wii: ESimsCam's static control parameters. SimInteractor::ResetSnapTimer reads the float
// at +0x54 and RayManipulator::ParseControls the one at +0x4C, through the block's address
// 0x513978.
struct ESimsCamControlParms {
    u8 pad_0x0[0x4c];
    f32 mDeadZone;   // 0x4c  a stick inside it is centred; our name
    u32 pad_0x50;
    f32 mSnapTime;   // 0x54
};

// Wii: ESimsCam, the live-mode camera. Only what the interactors use is declared.
// Wii: SimsCameraParameters, the camera's tuning. Wii keeps a vptr first, so PS2 = Wii - 4.
struct SimsCameraParameters {
    u8 pad_0x0[0x20];
    f32 mMinZoom;                  // 0x20  Wii +0x24
    f32 mMaxZoom;                  // 0x24  Wii +0x28, what GetMaxZoom returns in the normal mode
    u8 pad_0x28[0x8];
    f32 mMinZoomAlt;               // 0x30  GetMinZoom's answer while mZoomMode is 1
    f32 mMaxZoomAlt;               // 0x34
    f32 mMinTilt;                  // 0x38  Wii +0x4C
    f32 mMaxTilt;                  // 0x3c  Wii +0x50
    u8 pad_0x40[0x1c];
    f32 mMinFov;                   // 0x5c  Wii +0x70, the field of view at zoom ratio 0
    f32 mMaxFov;                   // 0x60  Wii +0x74, and at 1
    f32 mFarPlane;                 // 0x64
    u8 pad_0x68[0x20];
    f32 mLookatHeight;             // 0x88
    f32 mLookatHeightAlt;          // 0x8c  while mZoomMode is 1
    f32 mScreenLeft;               // 0x90  PointOffScreen's rectangle, names ours
    f32 mScreenTop;                // 0x94
    f32 mScreenRight;              // 0x98
    f32 mScreenBottom;             // 0x9c
    u8 pad_0xa0[0xdc];
    int mNoisePriority[7];         // 0x17c  by CameraNoiseSetting
    int mNoiseEnabled[7];          // 0x198
    u32 pad_0x1b4;
    int mZoomMode;                 // 0x1b8  1 picks the second zoom range and height. Name ours
    // vptr                           0x1bc

    // Wii's names; inlined on PS2.
    f32 GetMinZoom() const
    {
        if (mZoomMode != 1)
            return mMinZoom;
        return mMinZoomAlt;
    }
    f32 GetMaxZoom() const
    {
        if (mZoomMode != 1)
            return mMaxZoom;
        return mMaxZoomAlt;
    }
    f32 GetLookatHeight() const
    {
        if (mZoomMode != 1)
            return mLookatHeight;
        return mLookatHeightAlt;
    }
};

// Wii: CameraNoiseSetting, the shakes a camera can play. -1 is none.
enum CameraNoiseSetting { kCameraNoiseNone = -1 };

class ESimsCam {
public:
    enum CameraMode { kModeStatic = 3, kModePrevious = 4 }; // names ours
    enum eCameraParamIdx { };
    // One row of the defaults table, not read further.
    struct CameraParam {
        u8 pad_0x0[0x18];
    };

    // Wii keeps the vptr first and PS2 last, so PS2 = Wii - 4 throughout.
    SimsCameraParameters *mParams; // 0x00  Wii +0x04
    u8 pad_0x4[0x1fc];
    // 0x200  an E3DWindow first: GetWin. Its matrices make the camera 0x790 bytes, 16-aligned.
    u8 mWindow[0x350] __attribute__((aligned(16)));
    u8 mNoiseAnimator[0x110];      // 0x550  an EAnimController, which plays the shakes
    EVec3 mEye;                    // 0x660  what CalcEyePosition fills
    EVec3 mUp;                     // 0x66c  Wii +0x670, GetUp and SetUp
    u8 pad_0x678[0x50];
    u32 mNoiseAnims[7];            // 0x6c8  Wii +0x6CC, by CameraNoiseSetting; 0 is none
    u32 mControllerFilter;         // 0x6e4  Wii +0x6E8
    u8 pad_0x6e8[0xc];
    CameraMode mMode;              // 0x6f4  a CameraMode, what SetMode takes
    CameraMode mPrevMode;          // 0x6f8  Wii +0x6FC, what mode 4 goes back to
    EVec3 mTarget;                 // 0x6fc  Wii +0x700
    f32 mZoom;                     // 0x708  what SetZoom sets
    f32 mRotAng;                   // 0x70c  degrees, GetRotAng and SetRotAng
    f32 mTilt;                     // 0x710  Wii +0x714, GetTilt and SetTilt
    u32 pad_0x714;
    f32 mHeightOverWater;          // 0x718  below 0 the Sim is in the water (IsSimOnWater)
    u8 pad_0x71c[0x18];
    CameraNoiseSetting mNoise;     // 0x734  Wii +0x738, the shake playing
    u8 pad_0x738[0x34];
    EVec3 mStaticEye;              // 0x76c  UpdateStaticCamera's two; names ours
    EVec3 mStaticTarget;           // 0x778

    // vptr                           0x784

    static CameraParam s_defaultParams[]; // 0x525570  name ours

    ESimsCam(); // 0x308038
    static void *operator new(unsigned int size)
    {
        void *camera = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(camera, 0, size);
        return camera;
    }
    virtual ~ESimsCam(); // CHouseSelectMap's destructor calls it through the vptr

    // Wii: GetTarget, inlined on PS2 (PlaceManipulator::OnStart).
    const EVec3 *GetTarget() const { return &mTarget; }
    class E3DWindow *GetWin() { return (class E3DWindow *)mWindow; } // Wii's name
    f32 GetZoom() const { return mZoom; }
    f32 GetTilt() const { return mTilt; }
    // Wii: SetTilt and SetUp, inlined on PS2 (BlueprintInteractor::ExitBlueprintMode).
    void SetTilt(f32 tilt) { mTilt = tilt; }
    // Wii: SetRotAng, inlined on PS2 (AlignCameraToWorld).
    void SetRotAng(f32 angle)
    {
        mRotAng = angle;
        if (angle > 360.0f)
            mRotAng = angle - 360.0f;
        else if (angle < 0.0f)
            mRotAng = angle + 360.0f;
    }
    void SetUp(const EVec3 &up) { mUp = up; }
    const EVec3 &GetUp() const { return mUp; }
    f32 GetRotAng() const { return mRotAng; }
    CameraMode GetMode() const { return (CameraMode)mMode; }
    void AlignCameraToWorld();          // 0x345838  turns it to the nearest quarter
    void SetMode(CameraMode mode);      // 0x3457E8
    void SetZoom(f32 zoom);             // 0x308B58
    void Reset();                       // 0x345700, Wii's name
    void UpdateWin();                   // 0x3093E8, Wii's name
    void SetPos(const EVec3 &eye, const EVec3 &target, const EVec3 &up); // 0x30CD68, Wii's name
    // Wii: a function; inlined on PS2 (CameraDirector::ReleaseToGameCamera).
    void GetPos(EVec3 &eye, EVec3 &target, EVec3 &up) const
    {
        eye = mEye;
        target = mTarget;
        up = mUp;
    }
    float GetCurZoomRatio() const; // 0x308258, 0 to 1
    void SetTarget(const EVec3 &pos);   // 0x3455A0
    void ForceTarget(const EVec3 &pos); // 0x345CB8
    void UpdateStaticCamera(const EVec3 &a, const EVec3 &b); // 0x346098
    void CenterOnSelectedSim();         // 0x30C698
    // Wii's names from here.
    float GetFarPlane() const;               // 0x3455C0
    float GetFov();                          // 0x3455D0
    void SetFov(f32 fov);                    // 0x345618
    void ForceFullScreenViewport();          // 0x3456A8
    int IsSimOnWater(u16 a);                 // 0x345B00
    int PointOffScreen(const EVec3 &point);  // 0x345D20
    int PointOutsideScreenRect(const EVec3 &point, float left, float top, float right,
        float bottom);                       // 0x345D50
    void GetObjectPosition(EVec3 *pos, class cXObject *object) const;    // 0x345EE0
    void GetObjectOrientation(EVec3 *dir, class cXObject *object) const; // 0x345F80
    bool CursorNotActive();                  // 0x346048
    float ReadControllerZoom();              // 0x3460F0
    float ReadControllerRotation();          // 0x346148
    float ReadPlayerControllerRotationX();   // 0x3461A0
    static CameraParam *GetDefaultCameraParam(eCameraParamIdx index); // 0x346200
    EVec3 GetCursorPos();                    // 0x30DD18
    void SetActiveNoiseSetting(CameraNoiseSetting setting); // 0x30E020
    void SetWinPos(class E3DWindow &window); // 0x30D578
    void CalcEyePosition(EVec3 &eye, const EVec3 &target); // 0x30A1B0
    void ForcePosition(const EVec3 &eye, const EVec3 &target, const EVec3 &up); // 0x30CF40
    float CalcTiltFromZoom(f32 zoom) const;  // 0x3099D0
    int SetControllerFilterId(u32 id);  // 0x3460D0  stores it at +0x6E4, returns 1
    int ClearControllerFilterId();      // 0x3460E0  clears the word at +0x6E4, returns 1

    static ESimsCamControlParms s_newControlParms;
};

// Wii: CameraManager.
class CameraManager {
public:
    ESimsCam *mCamera; // 0x00

    CameraManager() : mCamera(0) {}
    static CameraManager *s_pSingleton; // 0x49A7A0  name ours
    static CameraManager *GetSingleton(); // 0x346710
    ESimsCam *GetCamera() const;          // 0x346758
};

// Wii: BlendFloat(t, a, b); inlined on PS2.
inline float BlendFloat(float t, float a, float b)
{
    return t * (b - a) + a;
}

#endif
