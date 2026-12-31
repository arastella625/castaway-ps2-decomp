#ifndef GAME_INTERACTOR_RAYINTERACTOR_H
#define GAME_INTERACTOR_RAYINTERACTOR_H

#pragma interface

#include "common/eastl.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/CursorMovementTracker.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/Physics.h"
#include "game/interactor/RayPicker.h"

class ISimInstance;
class PlumbBob;
class EInstance;

namespace InteractorModule {

// Wii: RayInteractor, the live-mode cursor that picks objects along a ray. PS2 vtable 0x4B0B78;
// it adds ResetSnapTimer after Interactor's slots. The layout is the Wii constructor's, whose
// bytes are words here; names without a Wii function are ours.
class RayInteractor : public Interactor {
public:
    u32 pad_0x6c;            // 0x6c
    f32 field_0x70;          // 0x70
    f32 mSnapTimer;          // 0x74
    int field_0x78;          // 0x78  ResetInputState clears it
    int field_0x7c;          // 0x7c
    int field_0x80;          // 0x80  -1 from the Wii constructor
    int field_0x84;          // 0x84  OnStart clears it
    int mSnapped;            // 0x88  ResetSnapTimer clears it
    PlumbBob *mPlumbBob;     // 0x8c  OnStop sets it to rest (state 3)
    Physics mPhysics;        // 0x90
    int mActive;             // 0xc0  GetSelectionRadius is 0 while it is clear
    EVec3 field_0xc4;        // 0xc4
    EVec3 mFloorPos;         // 0xd0  UpdateInteractorOnFloorPosition moves the cursor here
    f32 field_0xdc;          // 0xdc
    f32 field_0xe0;          // 0xe0
    f32 field_0xe4;          // 0xe4  OnStop sets -1
    bool field_0xe8;         // 0xe8  command 2's release clears it; the tracker's raw mode
    int mMovingToSim;        // 0xec  MoveToNewSim sets it, ResetCursor clears it
    int field_0xf0;          // 0xf0
    eastl::vector<ISimInstance *, eastl::allocator> field_0xf4;  // 0xf4
    eastl::vector<ISimInstance *, eastl::allocator> field_0x104; // 0x104
    int field_0x114;         // 0x114
    eastl::vector<EInstance *, eastl::allocator> field_0x118;    // 0x118
    EVec3 field_0x128;       // 0x128
    RayPicker mPicker;       // 0x134
    int mSimSwitcherOpen;    // 0x150
    int mRepeatDelay;        // 0x154
    int mOnGround;           // 0x158  Wii byte +0x144: CastRay's point is under 2. Name ours
    EVec3 mCameraRotationPoint; // 0x15c
    CursorMovementTracker mTracker; // 0x168
    EVec2 mCursor;           // 0x19c  the tracker's two answers: the cursor on the screen,
    EVec2 mCursorMove;       // 0x1a4  and the stick, which UpdateCameraPosition pans by

    RayInteractor(); // 0x15F498
    virtual ~RayInteractor();
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void UpdateObjectHighlights(EIObjectMan *man);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
    virtual void ResetInputState();
    virtual float GetSelectionRadius();
    virtual int ChooseAction(Interaction *action);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
    virtual void ResetSnapTimer();

    // Wii's names.
    void CastRay();                      // 0x160B50
    inline void ParseControls();
    inline bool ShouldCloseSimSwitcher();
    inline bool CurrentHitPointisValid() const;
    void ExecuteActionMenu();            // 0x160978
    void ReturnPlumbobToSim(PlumbBob *bob, EVec3 &pos); // 0x17A368
    void ResetCursor();                  // 0x17A238
    int IsSimulatorPaused();             // 0x17A370
    void SetupCamera();                  // 0x17A3C0
    int UpdateInteractorOnFloorPosition(); // 0x17A448
    void MoveToNewSim(const EVec3 &pos); // 0x17A470
    f32 GetCameraSpeedScaledByZoom();    // 0x17A4F8
    void CalculateCameraRotationPoint(); // 0x17A548
    void UpdateCameraPosition();         // 0x161A98
    void ClampPosToLot(EVec3 &pos, f32 *scale); // 0x161DB0
    EVec3 GetPositionAlongCamZ(f32 distance);   // 0x161C90
    void RaySceneObjectsIntersectTest(EIObjectMan *man); // 0x160F00

    static RayInteractor *m_SingletonRayInteractor; // 0x492060
    static EVec3 s_invalidPos;             // 0x50AC28
    static f32 m_CameraSpeedScaleFactor;   // 0x492068
    static f32 m_ScreenWidth;              // 0x49206C
    static f32 m_ScreenHeight;             // 0x492070
    static f32 m_sCameraPanningSpeed;      // 0x492074
    static f32 m_LotScaleFactor;           // 0x492078
    static f32 m_sMinimumCameraTurnRadius; // 0x49207C
};

}

#endif
