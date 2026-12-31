#ifndef GAME_CAMERADIRECTOR_H
#define GAME_CAMERADIRECTOR_H

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "base/core/ENDummy.h"
#include "game/animation/SAnimator2.h" // EAnimController

class AnimRef;
struct EAnimNote;
class EMat4;
class ESimsCam;

// Wii: CameraDirector, the in-game camera (game/unity on Wii); _globals + 0x1D0 holds the one
// instance. Only what decompiled code calls is declared. cXObjectPrims.cpp has its own view of
// the class, with the state word IsInControl reads.
// Field offsets are PS2's, Wii + 4 from 0x24C on (AttachDummy).
class CameraDirector {
public:
    u8 field_0x0[0x40];      // 0x00  an EMat4: InitSimsCamera points it where the camera looks
    u8 pad_0x40[0x40];
    u8 field_0x80[0x40];     // 0x80  an EMat4
    u8 mDefaultMat[0x40];    // 0xc0  an EMat4; AttachDummy falls back to it
    u8 field_0x100[0x40];    // 0x100  an EMat4
    u8 field_0x140[0x40];    // 0x140  an EMat4
    EAnimController mAnimator; // 0x180  InitAnim, StopAllTracks
    EVec3 mTarget;           // 0x230  Wii +0x22C, what the camera looks at. Names ours
    EVec3 mUp;               // 0x23c  Wii +0x238
    class FrameEffectsManager *mFrameEffects; // 0x248  Wii +0x244; GetFrameEffectsManager
    EMat4 *mDummyMat;        // 0x24c  Wii +0x248
    EMat4 *mOffsetMat;       // 0x250  Wii +0x24C
    ESimsCam *mCamera;       // 0x254  Wii +0x250; RegisterCurrentCamera stores it
    const AnimRef *mAnim;    // 0x258  Wii +0x254; the animation StartAnim started
    f32 mHoldTime;           // 0x25c  what SetHoldState takes. Name ours
    f32 mFov;                // 0x260  Wii +0x25C, radians. Name ours
    // The Sims camera's own values while the director has it: InitSimsCamera saves them and
    // ReleaseCurrentCamera puts them back. Names ours.
    f32 mSavedMinFov;        // 0x264
    f32 mSavedMaxFov;        // 0x268
    f32 mSavedParam_0x6c;    // 0x26c
    f32 mSavedParam_0x68;    // 0x270
    f32 mSavedTilt;          // 0x274
    f32 mGroundZ;            // 0x278  the height Interp follows both views down to. Name ours
    f32 mInterpStart;        // 0x27c  _sysclock's seconds when SetUpInterpCamera ran. Name ours
    f32 mInterpTime;         // 0x280  how long it takes. Name ours
    f32 mInterpFov;          // 0x284  the field of view it starts from, radians. Name ours
    f32 field_0x288;         // 0x288
    f32 mAnimTicks;          // 0x28c  ProcessPropertyEventTags: milliseconds not used yet
    f32 mAnimTime;           // 0x290  and the whole ones used so far. Names ours
    f32 field_0x294;         // 0x294  Wii +0x290
    int field_0x298;         // 0x298  Wii +0x294, a byte; 0 from the constructor
    int mForceDisableHud;    // 0x29c  Wii +0x298: ForceDisableHud, IsForceDisableHud
    int mFlags;              // 0x2a0  Wii +0x29C; bit 0 set means disabled (IsEnabled)
    u32 mControlFilter;      // 0x2a4  Wii +0x2A0; the stick filter DisableControls adds
    u32 pad_0x2a8;
    int mMode;               // 0x2ac  Wii +0x2A8; AttachDummy does nothing in mode 2
    int mState;              // 0x2b0  Wii +0x2AC; IsInControl
    int field_0x2b4;         // 0x2b4
    int field_0x2b8;         // 0x2b8  Wii +0x2B4, a byte
    int mIntroPlaying;       // 0x2bc  Wii +0x2B5, a byte: SetIsIntroPlaying. Name ours
    int field_0x2c0;         // 0x2c0  Wii +0x2B6, a byte
    int field_0x2c4;         // 0x2c4  Wii +0x2B7, a byte
    int field_0x2c8;         // 0x2c8  Wii byte +0x2B8; AttachDummy sets it
    int mLetterBox;          // 0x2cc  Wii +0x2B9, a byte
    int field_0x2d0;         // 0x2d0  Wii +0x2BA, a byte

    bool IsEnabled() const { return !(mFlags & 1); }
    // Wii: SetLockState, Disable and SetIsIntroPlaying, inlined on PS2
    // (ELiveMode::TriggerIntroCamera).
    void SetLockState() { mState = 1; }
    void Disable() { mFlags |= 1; }
    void SetIsIntroPlaying(bool playing) { mIntroPlaying = playing; }
    // Wii: a function; inlined on PS2 (AttachDummy). Masks the left stick while the camera
    // is driven.
    void DisableControls()
    {
        if (!mControlFilter && mCamera && _pCtrlMan->GetPlayerMapped()) {
            EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
            if (controller)
                mControlFilter = controller->AddFilter(0xf0000, "CameraDirector: mask LEFT stick control", 100);
        }
    }
    void AttachDummy(ENDummy *dummy, EMat4 *mat);

    // Wii: IsInControl and GetLetterBox, inlined on PS2 (HUDTarget::ShouldHUDBeVisible). States
    // 0 and 8 aren't in control; the same body as cXObjectPrims.cpp's view.
    bool IsInControl() const
    {
        bool inControl = false;
        if (mState)
            inControl = mState != 8;
        return inControl;
    }
    // Wii: a function; inlined on PS2 (RayInteractor::Draw).
    bool IsInSocialModePlayerControlledCameraMode() const { return mState == 8; }
    int GetLetterBox() const { return mLetterBox; }
    // Wii: a function; inlined on PS2 (SetupInterestFade).
    const EMat4 *GetOffsetMatrix() const { return mOffsetMat; }
    // Wii: IsLockedState, inlined on PS2 (EGlobal::IsSaveGameEnabled).
    bool IsLockedState() const { return mState == 1; }
    // Wii: a function; inlined on PS2 (ELiveMode::UpdateIntroCamera).
    bool IsHoldState() const { return mState == 2; }
    // Wii's name; out of line in HUDTarget::ShouldHUDBeVisible. Reads +0x29C.
    bool IsForceDisableHud() const; // 0x346670
    void ForceDisableHud(bool disable);
    void ReleaseCurrentCamera();              // 0x30ED20
    int AnimEventHandler(const AnimRef *anim, const EAnimNote &note, int arg); // 0x311698
    FrameEffectsManager *GetFrameEffectsManager(); // 0x3464F0  Wii's name
    void Draw(class ERC *erc);                     // 0x311390  Wii's name
    bool ReleaseToGameCamera();               // 0x30F970  Wii's name
    void CalcSimsCam();                       // 0x30FD30  Wii's name

    // 0x346220: the same body as the Wii's (Enable, EnableControls, then three EMat4::Id at
    // +0x140, +0x100 and +0x80), and LiveModeChangeHouseStateMachine::Reset calls it through
    // _globals + 0x1D0 where the Wii calls Reset.
    void Reset();
    void Update(); // 0x310B38  Wii's name
    CameraDirector(); // 0x30EB40
    ~CameraDirector(); // Wii: a function; inlined on PS2, in EGlobalReset.cpp
    void operator delete(void *block) { MainHeap()->Free(block); }
    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void SetCameraCutAnim(int anim);          // 0x30EFF0  Wii's name
    void UpdateCameraPosAndFOV();             // 0x310FE8  Wii's name
    void SetFOV(f32 radians);                 // 0x310820  Wii's name

    // Wii's names.
    void Enable() { mFlags &= ~1; }
    void RegisterCurrentCamera(ESimsCam *camera, bool force);     // 0x3462D8
    void InitCurrentCamera();                                     // 0x346310
    void InitSimsCamera();                                        // 0x30EBB0
    void EnableControls();                                        // 0x346368
    void SetHoldState(f32 time);                                  // 0x3464D8
    void InitAnim(int character);                                 // 0x346500
    bool StartAnim(int anim, bool a, bool b);                     // 0x3108F0
    bool StartAnim(const AnimRef *anim, bool a, bool b);          // 0x346528
    void LetterBox(bool on);                                      // 0x346590
    int ProcessAnimEvents(const AnimRef *anim, int from, int ticks); // 0x311570
    void ProcessPropertyEventTags();                              // 0x3465B0
    // Wii's names. The camera that hands back to the player: where it goes, how, and a step of it.
    enum CamDirInterpType { kCamDirInterp0 };
    void CalcCancelCam();                                         // 0x310088
    void SetUpInterpCamera(f32 time, CamDirInterpType type);      // 0x30F6E8
    bool Interp();                                                // 0x310308
    void UpdateAnimNoteTrack();                                   // 0x346570
    inline bool CheckCancelled();
    inline void ResetFromDummy(); // name ours
} __attribute__((aligned(16)));

#endif
