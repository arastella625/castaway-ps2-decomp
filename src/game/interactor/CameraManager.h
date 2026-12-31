#ifndef GAME_INTERACTOR_CAMERAMANAGER_H
#define GAME_INTERACTOR_CAMERAMANAGER_H

#pragma interface

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3.h"
#include "common/EVec4.h"
#include "game/level/ERLevel.h"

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
    u8 pad_0x0[0x10];
    f32 mCursorHeightRate; // 0x10  how much of the way the cursor rises a frame; our name
    u8 pad_0x14[0x18];
    int mFollowCursor; // 0x2c  CenterOnSelectedSim goes after the player's interactor. Name ours
    u8 pad_0x30[0x1c];
    f32 mDeadZone;   // 0x4c  a stick inside it is centred; our name
    u32 pad_0x50;
    f32 mSnapTime;   // 0x54
    u8 pad_0x58[0x24];
    f32 mPinRate;    // 0x7c  FollowPlayerInteractor: how much of the way out of the quad to follow
    u8 pad_0x80[0x10];
    // What the cursor's limits are blended between by the zoom. Names ours.
    f32 mLimitTopWidthMin; // 0x90
    f32 mLimitTopWidthMax; // 0x94
    f32 mLimitDepthMin;    // 0x98
    f32 mLimitDepthMax;    // 0x9c
    int mFollowSim;        // 0xa0  and after the Sim, by the second quad. Names ours
    u32 pad_0xa4;
    f32 mFollowRate;       // 0xa8  both by this much of the way
    // The second quad, which UpdateWin lays out before the camera. Names ours.
    f32 mQuadScale;        // 0xac  of the four after it
    f32 mQuadNear;         // 0xb0  how far away the near side is
    f32 mQuadNearWidth;    // 0xb4
    f32 mQuadFar;          // 0xb8
    f32 mQuadFarWidth;     // 0xbc
};

// Wii: ESimsCam, the live-mode camera. Only what the interactors use is declared.
// Wii: SimsCameraParameters, the camera's tuning. Wii keeps a vptr first, so PS2 = Wii - 4.
struct SimsCameraParameters {
    f32 field_0x0;                 // 0x00
    f32 field_0x4;                 // 0x04
    // Three pairs for CalcTranslationStiffness, CalcRotationStiffness and CalcZoomStiffness: at the
    // nearest zoom and at the furthest.
    f32 field_0x8;                 // 0x08
    f32 field_0xc;                 // 0x0c
    f32 field_0x10;                // 0x10
    f32 field_0x14;                // 0x14
    f32 field_0x18;                // 0x18
    f32 field_0x1c;                // 0x1c
    f32 mMinZoom;                  // 0x20  Wii +0x24
    f32 mMaxZoom;                  // 0x24  Wii +0x28, what GetMaxZoom returns in the normal mode
    f32 field_0x28;                // 0x28
    f32 field_0x2c;                // 0x2c
    f32 mMinZoomAlt;               // 0x30  GetMinZoom's answer while mZoomMode is 1
    f32 mMaxZoomAlt;               // 0x34
    f32 mMinTilt;                  // 0x38  Wii +0x4C
    f32 mMaxTilt;                  // 0x3c  Wii +0x50
    f32 mMinTiltAlt;               // 0x40  while mZoomMode is 1. Name ours
    f32 mMaxTiltAlt;               // 0x44
    EVec3 field_0x48;              // 0x48
    f32 field_0x54;                // 0x54
    f32 field_0x58;                // 0x58
    f32 mMinFov;                   // 0x5c  Wii +0x70, the field of view at zoom ratio 0
    f32 mMaxFov;                   // 0x60  Wii +0x74, and at 1
    f32 mFarPlane;                 // 0x64
    // Reset copies the two from a fresh set, like the fields of view. Names ours.
    f32 field_0x68;                // 0x68
    f32 field_0x6c;                // 0x6c
    f32 field_0x70;                // 0x70
    f32 field_0x74;                // 0x74
    f32 field_0x78;                // 0x78
    f32 field_0x7c;                // 0x7c
    f32 field_0x80;                // 0x80
    f32 field_0x84;                // 0x84
    f32 mLookatHeight;             // 0x88
    f32 mLookatHeightAlt;          // 0x8c  while mZoomMode is 1
    f32 mScreenLeft;               // 0x90  PointOffScreen's rectangle, names ours
    f32 mScreenTop;                // 0x94
    f32 mScreenRight;              // 0x98
    f32 mScreenBottom;             // 0x9c
    // Where ResetPos puts the camera: the angle is added to the Sim's. Names ours.
    f32 mStartRotAng;              // 0xa0
    f32 mStartTilt;                // 0xa4
    f32 mStartZoom;                // 0xa8
    EVec3 field_0xac;              // 0xac
    EVec3 mStartTarget;            // 0xb8
    EVec3 mStartUp;                // 0xc4
    // By CameraNoiseSetting, like the two after them.
    int field_0xd0[7];             // 0xd0
    u32 pad_0xec;
    EVec4 field_0xf0[7];           // 0xf0
    f32 field_0x160[7];            // 0x160
    int mNoisePriority[7];         // 0x17c  by CameraNoiseSetting
    int mNoiseEnabled[7];          // 0x198
    int field_0x1b4;               // 0x1b4  Wii +0x19B, a byte
    int mZoomMode;                 // 0x1b8  1 picks the second zoom range and height. Name ours
    // vptr                           0x1bc

    SimsCameraParameters(); // 0x307C28
    virtual ~SimsCameraParameters() {}
    // The Wii writes the five out for each shake; name ours.
    void SetNoise(int setting, f32 amount, int priority)
    {
        field_0xd0[setting] = 0;
        field_0xf0[setting] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
        field_0x160[setting] = amount;
        mNoisePriority[setting] = priority;
        mNoiseEnabled[setting] = 0;
    }
    // Wii's name; inlined on PS2 (ESimsCam::Update).
    inline void Validate();
    // GetMinZoom and GetMinTilt also have a copy of their own.
    f32 GetMinZoomOutOfLine() const; // 0x3454D8
    f32 GetMinTiltOutOfLine() const; // 0x3454F8
    // Wii's names; inlined on PS2.
    f32 GetMinZoom() const
    {
        if (mZoomMode != 1)
            return mMinZoom;
        return mMinZoomAlt;
    }
    f32 GetMinTilt() const
    {
        if (mZoomMode != 1)
            return mMinTilt;
        return mMinTiltAlt;
    }
    f32 GetMaxZoom() const
    {
        if (mZoomMode != 1)
            return mMaxZoom;
        return mMaxZoomAlt;
    }
    f32 GetMaxTilt() const
    {
        if (mZoomMode != 1)
            return mMaxTilt;
        return mMaxTiltAlt;
    }
    f32 GetLookatHeight() const
    {
        if (mZoomMode != 1)
            return mLookatHeight;
        return mLookatHeightAlt;
    }
};

// Wii: Quad, four corners on the ground. The Wii's names; the two inlined on PS2 are functions there.
struct Quad {
    EVec3 mCorners[4];

    bool IsInQuad(const EVec3 *point) const; // 0x45E048
    bool PinToQuad(EVec3 *point) const;      // 0x45E180
    EVec3 &GetCorner(int corner) { return mCorners[corner]; }
    void SetCorner(int corner, EVec3 &point) { mCorners[corner] = point; }
};

// Wii: CameraNoiseSetting, the shakes a camera can play. -1 is none.
enum CameraNoiseSetting { kCameraNoiseNone = -1 };

// Wii's name; 4 while CHouseSelectMap holds the camera still.
enum CameraAnimationMode {};

class ESimsCam {
public:
    enum CameraMode { kModeStatic = 3, kModePrevious = 4 }; // names ours
    enum eCameraParamIdx { };
    // One row of the defaults table, not read further.
    struct CameraParam {
        u8 pad_0x0[0xc];
        f32 mZoom; // 0x0c  TransitionToCameraParams takes the zoom range from two rows
        u32 pad_0x10;
        f32 mTilt; // 0x14  and the tilt's
    };

    // Wii: ESimsCam::CameraParameters. The camera keeps two: the one aimed at, whose four fields
    // are written out from 0x6fc, and the one in use.
    struct CameraParameters {
        EVec3 mTarget; // 0x00
        f32 mZoom;     // 0x0c
        f32 mRotAng;   // 0x10
        f32 mTilt;     // 0x14
    };

    // Wii keeps the vptr first and PS2 last, so PS2 = Wii - 4 throughout.
    SimsCameraParameters *mParams; // 0x00  Wii +0x04
    int mTrackState;               // 0x04  Wii +0x08: SetTrackSimCameraState. Name ours
    RaycastLastHit mTargetHit;     // 0x08  Wii +0x10; the three single ones' names are ours
    RaycastLastHit mSimHit;        // 0x38  Wii +0x40, FollowSimStiff's
    RaycastLastHit mEyeHit;        // 0x68  Wii +0x70, AdjustEyePositionForNoCameraZone's
    RaycastLastHit mLegalHits[6];  // 0x98  Wii +0xA0
    u8 pad_0x1b8[0x48];
    u8 mWindow[0x350] __attribute__((aligned(16))); // 0x200  an E3DWindow first: GetWin
    u8 mNoiseAnimator[0xb0];       // 0x550  an EAnimController, which plays the shakes
    u8 mQuads[2][0x30];            // 0x600  two Quads
    EVec3 mEye;                    // 0x660  what CalcEyePosition fills
    EVec3 mUp;                     // 0x66c  Wii +0x670, GetUp and SetUp
    EVec3 mCursorPos;              // 0x678  where the player pointed last. Name ours
    EVec3 field_0x684;             // 0x684  Wii +0x688
    EVec3 field_0x690;             // 0x690
    EVec3 field_0x69c;             // 0x69c
    f32 field_0x6a8;               // 0x6a8  Wii +0x6AC
    u8 pad_0x6ac[0xc];
    f32 field_0x6b8;               // 0x6b8  Wii +0x6BC
    f32 field_0x6bc;               // 0x6bc
    u32 pad_0x6c0;
    int field_0x6c4;               // 0x6c4  Wii +0x6C8
    u32 mNoiseAnims[7];            // 0x6c8  Wii +0x6CC, by CameraNoiseSetting; 0 is none
    u32 mControllerFilter;         // 0x6e4  Wii +0x6E8
    int field_0x6e8;               // 0x6e8
    int field_0x6ec;               // 0x6ec
    s16 field_0x6f0;               // 0x6f0  Wii +0x6F4
    CameraMode mMode;              // 0x6f4  a CameraMode, what SetMode takes
    CameraMode mPrevMode;          // 0x6f8  Wii +0x6FC, what mode 4 goes back to
    EVec3 mTarget;                 // 0x6fc  Wii +0x700
    f32 mZoom;                     // 0x708  what SetZoom sets
    f32 mRotAng;                   // 0x70c  degrees, GetRotAng and SetRotAng
    f32 mTilt;                     // 0x710  Wii +0x714, GetTilt and SetTilt
    f32 mSimHeightOverWater;       // 0x714  Wii +0x718, IsSimOnWater's. Name ours
    f32 mHeightOverWater;          // 0x718  below 0 the camera is over water (IsCameraOnWater)
    CameraParameters mActual;      // 0x71c  Wii +0x720. Update clears its target's z once it is over 5000
    CameraNoiseSetting mNoise;     // 0x734  Wii +0x738, the shake playing
    int field_0x738;               // 0x738  Wii +0x73C; SetAnimationMode stores its mode here
    int field_0x73c;               // 0x73c  Wii +0x740, a byte, and the next three
    int field_0x740;               // 0x740
    int field_0x744;               // 0x744
    int field_0x748;               // 0x748
    int mMoved;                    // 0x74c  Wii: GetbMoved
    u32 pad_0x750;
    int field_0x754;               // 0x754  Wii +0x746 and +0x747, bytes: either stops the controls
    int field_0x758;               // 0x758
    int mInterpolatingInLivemode;  // 0x75c  Wii: InterpolatingInLivemode
    int field_0x760;               // 0x760  Wii +0x749, a byte: GetStateFromFlag looks at the ground only with it
    f32 field_0x764;               // 0x764  Wii +0x74C: ResetPos clears it
    int mEyeAdjusted;              // 0x768  Wii +0x750, a byte: the eye was moved to a legal place. Name ours
    EVec3 mStaticEye;              // 0x76c  UpdateStaticCamera's two; names ours
    EVec3 mStaticTarget;           // 0x778
    // vptr                           0x784

    virtual ~ESimsCam(); // CHouseSelectMap's destructor calls it through the vptr
    // Wii's names: a function there, inlined on PS2 (Player::Reset), as is the operator.
    static CameraMode m_modeDef; // 0x49A790
    ESimsCam();                  // 0x308038
    void *operator new(unsigned int size)
    {
        void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
        memset(block, 0, size);
        return block;
    }
    void Init()
    {
        field_0x6c4 = 0;
        field_0x738 = 0;
        field_0x6e8 = 0;
        field_0x6ec = 0;
        mMode = m_modeDef;
        mPrevMode = m_modeDef;
    }
    virtual void Update();

    static SimsCameraParameters s_params; // 0x513A40  Wii's name

    static CameraParam s_defaultParams[]; // 0x525570  name ours

    // Wii: GetTarget, inlined on PS2 (PlaceManipulator::OnStart).
    const EVec3 *GetTarget() const { return &mTarget; }
    class E3DWindow *GetWin() { return (class E3DWindow *)mWindow; } // Wii's name
    const EVec3 &GetEye() const { return mEye; }                       // Wii's name
    class EAnimController *GetNoiseAnimator() { return (class EAnimController *)mNoiseAnimator; } // name ours
    f32 GetZoom() const { return mZoom; }
    bool GetbMoved() const { return mMoved != 0; } // Wii's name, inlined on PS2
    f32 GetTilt() const { return mTilt; }
    // Wii: SetTilt and SetUp, inlined on PS2 (BlueprintInteractor::ExitBlueprintMode).
    CameraParameters &GetAimedAt() { return *(CameraParameters *)&mTarget; } // name ours
    Quad &GetQuad(int i) { return *(Quad *)mQuads[i]; }                      // name ours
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
    int InterpolatingInLivemode() const { return mInterpolatingInLivemode; }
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
    // Wii's name; inlined on PS2 (CameraDirector::CalcSimsCam).
    void SetCenterNew(bool on) { field_0x744 = on; }
    void SetPosAndReset(const EVec3 &eye, const EVec3 &target, const EVec3 &up); // 0x30CBB8  Wii's name
    void SetTarget(const EVec3 &pos);   // 0x3455A0
    void ForceTarget(const EVec3 &pos); // 0x345CB8
    void UpdateStaticCamera(const EVec3 &a, const EVec3 &b); // 0x346098
    void CenterOnSelectedSim();         // 0x30C698
    // Wii's names from here.
    float GetFarPlane() const;               // 0x3455C0
    float GetFov();                          // 0x3455D0
    float GetNearPlane();                    // 0x3082F8  Wii's name
    void DrawCameraInfo(class ERC *erc);     // 0x30E800  Wii's name
    void SetFov(f32 fov);                    // 0x345618
    float GetCursorSpeed() const;            // 0x30DE78
    // Named by their place after GetCursorSpeed on the Wii, and the same body.
    float GetCursorLimitTopWidth() const;    // 0x30DF00
    float GetCursorLimitDepth() const;       // 0x30DF90
    static f32 CalcPitch(const EVec3 &direction); // 0x30DC38
    f32 GetZoomBasedHeightOffset(f32 zoom);  // 0x345A80
    void ForceFullScreenViewport();          // 0x3456A8
    int IsCameraOnWater();                   // 0x345B00  its callers pass nothing: not IsSimOnWater
    // By its body, the Wii's too, and its place in SetTrackSimCameraState.
    bool IsSimOnWater(u16 surface);          // 0x345C10
    bool IsCameraIllegalFlagSet(u16 flags);  // 0x345C58
    int GetStateFromFlag(u16 flags, bool a); // 0x30BA70
    inline void SetTrackSimCameraState(class cXPerson *person);
    void TransitionToCameraParams(eCameraParamIdx from, eCameraParamIdx to); // 0x30BD20
    void UpdateTrackSimCameraState(class SAnimator2 *animator, class cXPerson *person,
                                   EVec3 pos); // 0x30BB90
    bool IsCameraCloseToGround(EVec3 pos);   // 0x345B28
    void InterpolateSmoothCameraHeight(EVec3 &eye, f32 z, CameraParameters &params); // 0x30B328
    void ResetPos(f32 angle);                // 0x30B628
    bool AdjustEyePositionForNoCameraZone(EVec3 &eye, EVec3 &target, bool a); // 0x345978
    void FindLegalCameraPosition(EVec3 &eye, EVec3 &target); // 0x30A898
    inline void FindZoomTiltFromHorizontalDistance(f32 distance, f32 &zoom, f32 &tilt); // Wii's name
    bool IsManipulatorOnIllegalSpot();       // 0x30D450
    void FollowPlayerInteractor();           // 0x308580
    void FollowSimStiff();                   // 0x30B850
    bool HandlePlayerRotation();             // 0x308BF0
    bool HandleRotation();                   // 0x308DA0
    bool HandleZoom();                       // 0x3091B8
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
    static f32 CalcZAxisTheta(const EVec3 &direction); // 0x345DF0  Wii's name
    // Wii's name, a function there: the numbers in use become the ones aimed at, all at once.
    void SnapActualCameraParamsToTarget() { mActual = GetAimedAt(); }
    void SnapActualCameraParamsToTargetOutOfLine(); // 0x345C80  its own copy
    inline f32 CalcTranslationStiffness() const;
    inline f32 CalcZoomStiffness() const;
    inline f32 CalcRotationStiffness() const;
    void InterpolateActualCameraParamsToTarget(f32 seconds); // 0x30C0E8  Wii's name, as is the next
    EVec3 ApplyNoise(const EVec3 &eye, const EVec3 &target, const EVec3 &up); // 0x30E130
    // Wii's names. All four turn the line between the parameters' two points by the tilt and the
    // angle, and go the zoom's length along it from the target.
    void CalcEyePosition(EVec3 &eye, const CameraParameters &params) const; // 0x30A1B0
    void CalcAndAdjustEyePosition(EVec3 &eye, CameraParameters &params);    // 0x30A520
    void CalcEyePositionRayInteractorMode(EVec3 &eye, CameraParameters &params); // 0x309A78
    void CalcEyePositionBluePrintMode(EVec3 &eye, const CameraParameters &params); // 0x309E30
    void UpdateCameraPositionForTerrainDetection(CameraParameters &params); // 0x30AF80
    f32 GetNearPlane();                      // 0x3082F8  Wii's name, as is the next
    u16 CalRoomId(const EVec3 &pos) const;   // 0x30D368
    void ForcePosition(const EVec3 &eye, const EVec3 &target, const EVec3 &up); // 0x30CF40
    // Wii's name. The last flag isn't read.
    void SetAnimationMode(CameraAnimationMode mode, cXObject *from, cXObject *to, bool a); // 0x346028
    float CalcTiltFromZoom(f32 zoom) const;  // 0x3099D0
    int SetControllerFilterId(u32 id);  // 0x3460D0  stores it at +0x6E4, returns 1
    void ValidateCursorPosition(EVec3 *pos); // 0x30D118  Wii's name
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
    void SetCamera(ESimsCam *camera);     // 0x346750
    ESimsCam *GetCamera() const;          // 0x346758
    void Update() const;                  // 0x346690
};

// Wii: BlendFloat(t, a, b); inlined on PS2.
inline float BlendFloat(float t, float a, float b)
{
    return t * (b - a) + a;
}

#endif
