#ifndef GAME_INTERACTOR_SIMINTERACTOR_H
#define GAME_INTERACTOR_SIMINTERACTOR_H

#pragma interface

#include "game/interactor/Interactor.h"

// Wii: ESimsCam's static control parameters. ResetSnapTimer reads the float at +0x50, the
// offset the Wii build uses, which puts the PS2 block at 0x51397C.
struct ESimsCamControlParms {
    u8 pad_0x0[0x50];
    f32 mSnapTime;   // 0x50
};

class ESimsCam {
public:
    static ESimsCamControlParms s_newControlParms;
};

namespace InteractorModule {

// Wii: SimInteractor, the live-mode cursor. PS2 vtable 0x4B1250; it adds GetBeamScale and
// ResetSnapTimer after Interactor's slots. The PS2 offsets of its fields differ from the
// Wii's by more than a constant (Wii 0x164 -> 0x190, 0x171 -> 0x1A4).
class SimInteractor : public Interactor {
public:
    u8 pad_0x6c[0x124];
    f32 mSnapTimer;          // 0x190  Wii +0x164; ResetSnapTimer
    int field_0x194;         // 0x194  ResetInputState and command 1's release clear it
    int field_0x198;         // 0x198  ImmediatelyCutCursorAndCameraToPos sets it
    u8 pad_0x19c[8];
    int mSnapped;            // 0x1a4  Wii byte +0x171; ResetSnapTimer clears it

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
};

}

#endif
