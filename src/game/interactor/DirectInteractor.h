#ifndef GAME_INTERACTOR_DIRECTINTERACTOR_H
#define GAME_INTERACTOR_DIRECTINTERACTOR_H

#pragma interface

#include "base/core/EContainerStream.h"
#include "game/interactor/Interactor.h"

class PlumbBob;
class IBaseSimInstance;
class cXObject;
class cXPerson;

namespace InteractorModule {

// Wii: DirectInteractor, the interactor that drives the player's Sim directly. PS2 vtable
// 0x4B1528 (its slots pair with the Wii's __vt__Q216InteractorModule16DirectInteractor).
// game/simulator/core/cXObjectPrims.cpp and core2/cXPerson.cpp have their own views of it.
class DirectInteractor : public Interactor {
public:
    u32 pad_0x6c[2];
    int field_0x74;           // 0x74  Wii byte +0x70; OnStart clears it and the next
    int field_0x78;           // 0x78  Wii byte +0x71
    cXPerson *mPerson;        // 0x7c  the Sim the player drives
    u32 pad_0x80;
    PlumbBob *mPlumbBob;      // 0x84  OnStop stores PlumbBob::GetPlumbob()
    u32 pad_0x88;
    int mAutonomous;          // 0x8c  Wii byte +0x81, IsAutonomous; SetAutonomous sets it
    int mCancelTimerOn;       // 0x90  Wii byte +0x82; StartCancelTimer, ClearCancelTimer
    f32 mCancelTimer;         // 0x94  seconds since it started
    int mSimSwitcherOn;       // 0x98  Wii byte +0x88; command 0x12 held
    int field_0x9c;           // 0x9c  Wii +0x8C
    u32 pad_0xa0;
    int field_0xa4;           // 0xa4  Wii byte +0x94; set when the left stick moves
    u32 pad_0xa8[2];
    TNodeList<IBaseSimInstance *> mMenuObjects; // 0xb0  name ours
    IBaseSimInstance *mAdvanceRightISim; // 0xbc  Wii's names for the three, by their setters
    IBaseSimInstance *mAdvanceLeftISim;  // 0xc0
    IBaseSimInstance *mExpandedMenuISim; // 0xc4
    u32 pad_0xc8;
    int mInObjectMenu;        // 0xcc  Wii byte +0xB5; StopInObjectMenu and ChooseAction clear it

    virtual ~DirectInteractor();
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
    virtual void ResetIdleTime();
    virtual float GetSelectionRadius();
    virtual void ExecuteObjectActionMenu(cXObject *object);
    virtual void StopInObjectMenu();
    virtual int ChooseAction(Interaction *action);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);

    // Wii's names, in the Wii's order.
    void SetAdvanceRightISim(cXObject *object); // 0x176068
    void SetAdvanceLeftISim(cXObject *object);  // 0x1760A8
    void SetExpandedMenuISim(cXObject *object); // 0x1760E8
    void SetLeftArrow(bool on);                 // 0x176128
    void SetRightArrow(bool on);                // 0x176150
    // The two with their bodies: ResetDisplayArrows contains them.
    inline void SetLeftArrowInline(bool on);
    inline void SetRightArrowInline(bool on);
    void ResetDisplayArrows(TNodeList<IBaseSimInstance *> &objects, NLIteratorPtrType *&current); // 0x176178
    void GetInteractionMenuObjects(TNodeList<IBaseSimInstance *> &objects); // 0x14B7D0
    bool IsSimulatorPaused();                   // 0x1761D8
    void StartCancelTimer();                    // 0x176240
    void ClearCancelTimer();                    // 0x176250
    void CancelQueuedActions();                 // 0x176260
    // Their bodies, which OnCommandPressed inlines.
    inline void ClearCancelTimerInline();
    inline void CancelQueuedActionsInline();
    bool CheckCancelTimer();                    // 0x1762C0
    void SetupCamera();                         // 0x176578
    void SetAutonomous();
    void SendNeutralFreeMoveInput();            // 0x175F28

    static EVec3 s_invalidPos;                  // 0x50ABC0
    // Wii's name. Declared for ActionMenu::CloseMenu.
    void ClearUsingEdithMenu(); // 0x176698
};

}

#endif
