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
    // Wii: UpdateControlStatus sets it: 0 the animation has the Sim, 1 the stick has, 2 a snap is
    // pending, 3 the camera director is in control.
    u32 pad_0x6c;
    int mControlStatus;       // 0x70
    int field_0x74;           // 0x74  Wii byte +0x70; InitPlayerPos sets it, OnStart clears it
    int field_0x78;           // 0x78  Wii byte +0x71
    cXPerson *mPerson;        // 0x7c  the Sim the player drives
    f32 mReach;               // 0x80  Wii +0x78: ShouldHighlightObject's arc. Name ours
    PlumbBob *mPlumbBob;      // 0x84  OnStop stores PlumbBob::GetPlumbob()
    int field_0x88;           // 0x88  InitPlayerPos sets it once the Sim is on the lot
    int mAutonomous;          // 0x8c  Wii byte +0x81, IsAutonomous; SetAutonomous sets it
    int mCancelTimerOn;       // 0x90  Wii byte +0x82; StartCancelTimer, ClearCancelTimer
    f32 mCancelTimer;         // 0x94  seconds since it started
    int mSimSwitcherOn;       // 0x98  Wii byte +0x88; command 0x12 held
    int field_0x9c;           // 0x9c  Wii +0x8C
    f32 field_0xa0;           // 0xa0  Wii +0x90; the constructor sets 1
    int field_0xa4;           // 0xa4  Wii byte +0x94; set when the left stick moves
    bool mMoved;              // 0xa8  Wii byte +0x95: the Sim moved since the last frame. Name ours
    int mNumHighlighted;      // 0xac  Wii +0x98: UpdateObjectHighlights counts them. Name ours
    TNodeList<IBaseSimInstance *> mMenuObjects; // 0xb0  name ours
    IBaseSimInstance *mAdvanceRightISim; // 0xbc  Wii's names for the three, by their setters
    IBaseSimInstance *mAdvanceLeftISim;  // 0xc0
    IBaseSimInstance *mExpandedMenuISim; // 0xc4
    int field_0xc8;           // 0xc8  Wii byte +0xB4; set when the menu closes for other objects
    int mInObjectMenu;        // 0xcc  Wii byte +0xB5; StopInObjectMenu and ChooseAction clear it

    inline DirectInteractor(); // InteractorManager.cpp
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

    // Wii's names. All but InitPlayerPos and InterpretFreeMoveInput are inlined on PS2.
    bool InitPlayerPos();                       // 0x14A2E8
    void InterpretFreeMoveInput();              // 0x14A4D8
    void ExecuteActionMenu();                   // 0x14BF60
    inline void ParseControls();
    inline bool CameraDirectorPermitsDirectControl();
    inline void UpdateControlStatus();
    inline void UpdateInteractorPos();
    inline void SetVelocityModifiers();
    inline void UpdatePlumbBob();
    inline void SendNeutralFreeMoveInputInline();
    inline bool ShouldCloseSimSwitcher();       // name ours

    // Wii's names, in the Wii's order.
    void SetAdvanceRightISim(cXObject *object); // 0x176068
    void SetAdvanceLeftISim(cXObject *object);  // 0x1760A8
    void SetExpandedMenuISim(cXObject *object); // 0x1760E8
    bool ShouldHighlightObject(cXObject *object, f32 radius); // 0x14B8B8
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

    static f32 c_SelectionConeAngle;            // 0x50ABB8  Wii's name, in the namespace there
    static EVec3 s_invalidPos;                  // 0x50ABC0
    // Update's local static last_pos and its guard on the Wii, as members so that they have names.
    static EVec3 s_lastPos;                     // 0x50AB78
    static int s_lastPosReady;                  // 0x50AB84
    // Wii's name. Declared for ActionMenu::CloseMenu.
    void ClearUsingEdithMenu(); // 0x176698
};

}

#endif
