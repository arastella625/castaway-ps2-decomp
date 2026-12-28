#ifndef GAME_INTERACTOR_SIMINTERACTOR_H
#define GAME_INTERACTOR_SIMINTERACTOR_H

#pragma interface

#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/FadeSquare.h"
#include "game/interactor/Physics.h"

class PlumbBob;

namespace InteractorModule {

// Wii: SimInteractor, the live-mode cursor. PS2 vtable 0x4B1250; it adds GetBeamScale and
// ResetSnapTimer after Interactor's slots. The PS2 offsets of its fields differ from the
// Wii's by more than a constant (Wii 0x164 -> 0x190, 0x171 -> 0x1A4).
class SimInteractor : public Interactor {
public:
    // Wii: EBound3's constructor, an empty box at the origin. Kept here because the other users
    // of EBound3 were matched without one.
    struct OverlapBound : public EBound3 {
        OverlapBound() { mMin = mMax = EVec3(0.0f); }
        EBound3 &operator=(const EBound3 &other) { return EBound3::operator=(other); }
    };

    u32 pad_0x6c;            // 0x6c
    FadeSquare mSquares[10]; // 0x70  Wii +0x6C
    int field_0x188;         // 0x188  Wii +0x15C
    f32 mBeamTime;           // 0x18c  Wii +0x160; GetBeamScale
    f32 mSnapTimer;          // 0x190  Wii +0x164; ResetSnapTimer
    int field_0x194;         // 0x194  ResetInputState and command 1's release clear it
    int field_0x198;         // 0x198  ImmediatelyCutCursorAndCameraToPos sets it
    u32 field_0x19c;         // 0x19c  Wii +0x16C, -1 from the constructor
    int field_0x1a0;         // 0x1a0  Wii byte +0x170
    int mSnapped;            // 0x1a4  Wii byte +0x171; ResetSnapTimer clears it
    PlumbBob *mPlumbBob;     // 0x1a8  Wii +0x174; OnStop sets it
    Physics mPhysics;        // 0x1ac  Wii +0x178
    EVec3 mOverlapPos;       // 0x1dc  Wii +0x1A8; centre of the nearest overlapping object
    f32 mOverlapDistSq;      // 0x1e8  Wii +0x1B4
    OverlapBound mOverlapBound;   // 0x1ec  Wii +0x1B8
    EVec3 mLastOverlapPos;   // 0x204  Wii +0x1D0
    EVec3 field_0x210;       // 0x210  Wii +0x1DC
    u32 pad_0x21c;           // 0x21c
    int mActive;             // 0x220  Wii +0x1EC; GetSelectionRadius is 0 while it is clear
    EVec3 field_0x224;       // 0x224  Wii +0x1F0
    cXObject *mOverlapObject; // 0x230  Wii +0x1FC
    int field_0x234;         // 0x234  Wii +0x200
    int mSimSwitcherOpen;    // 0x238  Wii byte +0x204; set when command 0x12 opens the switcher
    int mRepeatDelay;        // 0x23c  Wii +0x208; command 0x12's repeat sets it to 10

    SimInteractor();           // 0x1638B8
    virtual ~SimInteractor();  // 0x17A698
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
    virtual void UpdateOverlapIntersection(OverlapData *data);
    virtual int ChooseAction(Interaction *action);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
    virtual float GetBeamScale();
    virtual void ResetSnapTimer();

    FadeSquare *GetFadeSquare(int i) { return &mSquares[i]; } // Wii's name
    bool IsSimulatorPaused(); // 0x17ABE0
    void SetupCamera();       // 0x17AC10
    // Wii's names; ParseControls and ShouldCloseSimSwitcher (ours) are inlined on PS2.
    void ExecuteActionMenu(); // 0x164D30
    void ReturnPlumbobToSim(PlumbBob *bob, EVec3 &pos); // 0x17ABD8
    inline void ParseControls();
    inline bool ShouldCloseSimSwitcher();

    static EVec3 s_invalidPos; // 0x50AC38

    void ImmediatelyCutCursorAndCameraToPos(const EVec3 &pos);
};

}

#endif
