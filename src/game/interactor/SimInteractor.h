#ifndef GAME_INTERACTOR_SIMINTERACTOR_H
#define GAME_INTERACTOR_SIMINTERACTOR_H

#pragma interface

#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

class PlumbBob;

namespace InteractorModule {

// Wii: SimInteractor, the live-mode cursor. PS2 vtable 0x4B1250; it adds GetBeamScale and
// ResetSnapTimer after Interactor's slots. The PS2 offsets of its fields differ from the
// Wii's by more than a constant (Wii 0x164 -> 0x190, 0x171 -> 0x1A4).
class SimInteractor : public Interactor {
public:
    u8 pad_0x6c[0x120];
    f32 mBeamTime;           // 0x18c  Wii +0x160; GetBeamScale
    f32 mSnapTimer;          // 0x190  Wii +0x164; ResetSnapTimer
    int field_0x194;         // 0x194  ResetInputState and command 1's release clear it
    int field_0x198;         // 0x198  ImmediatelyCutCursorAndCameraToPos sets it
    u8 pad_0x19c[8];
    int mSnapped;            // 0x1a4  Wii byte +0x171; ResetSnapTimer clears it
    PlumbBob *mPlumbBob;     // 0x1a8  Wii +0x174; OnStop sets it
    u8 pad_0x1ac[0x30];
    EVec3 mOverlapPos;       // 0x1dc  Wii +0x1A8; centre of the nearest overlapping object
    f32 mOverlapDistSq;      // 0x1e8  Wii +0x1B4
    EBound3 mOverlapBound;   // 0x1ec  Wii +0x1B8
    EVec3 mLastOverlapPos;   // 0x204  Wii +0x1D0
    u8 pad_0x210[0x10];
    int mActive;             // 0x220  Wii +0x1EC; GetSelectionRadius is 0 while it is clear
    u8 pad_0x224[0xc];
    cXObject *mOverlapObject; // 0x230  Wii +0x1FC
    u8 pad_0x234[4];
    int mSimSwitcherOpen;    // 0x238  Wii byte +0x204; set when command 0x12 opens the switcher
    int mRepeatDelay;        // 0x23c  Wii +0x208; command 0x12's repeat sets it to 10

    virtual ~SimInteractor();  // 0x17A698, not written yet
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

    void ImmediatelyCutCursorAndCameraToPos(const EVec3 &pos);
};

}

#endif
