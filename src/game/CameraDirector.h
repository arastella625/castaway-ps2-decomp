#ifndef GAME_CAMERADIRECTOR_H
#define GAME_CAMERADIRECTOR_H

#include "common/types.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

class EMat4;

// Wii: ENDummyPoint, one point of a dummy; AttachDummy takes the matrix at +0x10 of the first.
struct ENDummyPoint {
    u8 pad_0x0[0x10];
    u8 mMat[0x40];        // 0x10  an EMat4
};

// Wii: ENDummy, an animated attachment point. Wii's TArray of points is at +0x4C.
class ENDummy {
public:
    u8 pad_0x0[0x48];
    ENDummyPoint *mPoints; // 0x48
};

// Wii: CameraDirector, the in-game camera (game/unity on Wii); _globals + 0x1D0 holds the one
// instance. Only what decompiled code calls is declared. cXObjectPrims.cpp has its own view of
// the class, with the state word IsInControl reads.
// Field offsets are PS2's, Wii + 4 from 0x24C on (AttachDummy).
class CameraDirector {
public:
    u8 pad_0x0[0xc0];
    u8 mDefaultMat[0x40];    // 0xc0  an EMat4; AttachDummy falls back to it
    u8 pad_0x100[0x14c];
    EMat4 *mDummyMat;        // 0x24c  Wii +0x248
    EMat4 *mOffsetMat;       // 0x250  Wii +0x24C
    int mControlsEnabled;    // 0x254  Wii +0x250; DisableControls filters only when set
    int field_0x258;         // 0x258
    u32 pad_0x25c[0xe];
    f32 field_0x294;         // 0x294  Wii +0x290
    u32 pad_0x298;
    int mForceDisableHud;    // 0x29c  Wii +0x298: ForceDisableHud, IsForceDisableHud
    u32 mFlags;              // 0x2a0  Wii +0x29C; bit 0 set means disabled (IsEnabled)
    u32 mControlFilter;      // 0x2a4  Wii +0x2A0; the stick filter DisableControls adds
    u32 pad_0x2a8;
    int mMode;               // 0x2ac  Wii +0x2A8; AttachDummy does nothing in mode 2
    int mState;              // 0x2b0  Wii +0x2AC; IsInControl
    u32 pad_0x2b4[2];
    int mIntroPlaying;       // 0x2bc  Wii +0x2B5, a byte: SetIsIntroPlaying. Name ours
    u32 pad_0x2c0[2];
    int field_0x2c8;         // 0x2c8  Wii byte +0x2B8; AttachDummy sets it
    int mLetterBox;          // 0x2cc  Wii +0x2B9, a byte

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
        if (!mControlFilter && mControlsEnabled && _pCtrlMan->GetPlayerMapped()) {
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
    // Wii's name; out of line in HUDTarget::ShouldHUDBeVisible. Reads +0x29C.
    bool IsForceDisableHud() const; // 0x346670
    void ForceDisableHud(bool disable);
    void ReleaseCurrentCamera();              // 0x30ED20

    // 0x346220: the same body as the Wii's (Enable, EnableControls, then three EMat4::Id at
    // +0x140, +0x100 and +0x80), and LiveModeChangeHouseStateMachine::Reset calls it through
    // _globals + 0x1D0 where the Wii calls Reset.
    void Reset();
};

#endif
