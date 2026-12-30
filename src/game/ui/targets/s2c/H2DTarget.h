#ifndef GAME_UI_TARGETS_S2C_H2DTARGET_H
#define GAME_UI_TARGETS_S2C_H2DTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/targets/tsc5/TutorialGUIManager.h"

class ActionMenu;
class BString2;
class ERC;
class ITBTarget;
class MDITarget;
class MODTarget;
class MOTTarget;
class RSPTarget;
class UIDialog;
class cXPerson;
class ERShader;
class Interaction;

// Wii: H2DTarget, the in-game HUD. Wii reaches it at _gd +0x48, PS2 at +0x54. PS2 vtable
// 0x4CE610: GetLocalizable is UIObjectBase's. Only the fields other code reads are known.
class H2DTarget : public UIObjectBase {
public:
    // Wii: ReleasePause, static. GOLTarget's destructor calls it with true; H2DTarget's calls it
    // with false while the pause count at 0x4997EC is not 0.
    static void ReleasePause(bool a); // 0x2A0268
    // Wii's names. Opens the screen for what a station (a crafting bench, 0x1A to 0x21) makes:
    // false when it has nothing to make.
    bool AutolaunchCrafting(int station); // 0x2A0898
    s16 GetCraftingResult();              // 0x2BBF40, the plan the crafting screen accepted
    void ToggleHutObjectTransparency();   // 0x2BBF50
    void SelectedPersonChanged(class cXPerson *person); // 0x2BBA60
    // Wii: IncPause, static; SequenceManager::StartSequence calls it with true.
    static void IncPause(bool a);     // 0x2BB960
    static int s_PauseCount;          // 0x4997EC, name ours
    // The UI objects the HUD owns; the destructor deletes each through its vtable. PS2 offsets
    // here are Wii's less 0x1C. Names ours where Wii gives none.
    class ERFont *mFont;      // 0x88  Wii +0xA4
    MODTarget *mMood;         // 0x8c  Wii +0xA8, the mood panel
    ActionMenu *mActionMenu;  // 0x90  Wii +0xAC
    u32 field_0x94;           // 0x94
    MOTTarget *mMotives;      // 0x98  Wii +0xB4, the motives panel
    RSPTarget *mRelationships; // 0x9c  Wii +0xB8, the relationship side panel
    class ACTTarget *mAction; // 0xa0  Wii +0xBC, the action queue. Name ours.
    ITBTarget *mThoughtBalloon; // 0xa4  Wii +0xC0, made on first use
    MDITarget *mModeless;     // 0xa8  Wii +0xC4, the modeless dialogs
    UIObjectBase *field_0xac; // 0xac
    class SWSTarget *mSimSwitcher; // 0xb0  Wii +0xCC. Name ours.
    UIObjectBase *field_0xb4; // 0xb4  Wii +0xD0
    u32 field_0xb8;
    int field_0xbc;           // 0xbc  RMDTarget's two arguments. Names ours.
    int field_0xc0;           // 0xc0
    bool mRewardMoment;       // 0xc4  Update opens a reward moment while set. Name ours.
    bool mRewardMomentClosed; // 0xc8  Wii +0xE1, a byte: RewardMomentDialogClosed sets it
    bool mTextButtonPressed;  // 0xcc  as last told to the open side panel. Name ours.
    u32 mFilter;              // 0xd0  Wii +0xEC, the Apt viewer's button filter id
    bool mCancelPressed;      // 0xd4  the cancel button was down. Name ours.
    u32 field_0xd8;           // 0xd8
    // 0xdc  Wii +0xF0, a byte: the action queue has the d-pad. ACTCancelModeExited clears it and
    // pops the filter that was pushed for it.
    bool mActionCancelMode;
    u32 mActionCancelFilter;  // 0xe0  Wii +0xF4
    int mSidePanel;           // 0xe4  Wii +0xF8, the side panel that is open: 2 relationships
    int mLoadStep;            // 0xe8  Update makes one panel a frame until 100. Name ours.
    f32 field_0xec;           // 0xec  Wii +0x100: IsActionMenuFlashReady wants it over 3
    UISimulatorSupport::TutorialGUIManager mTutorial; // 0xf0  Wii +0x104
    bool mSpeedControlsEnabled; // 0x214
    u32 mLastSpeedButtons;    // 0x218  the speed buttons, this frame and the last. Names ours.
    u32 mSpeedButtons;        // 0x21c
    int mLastSpeed;           // 0x220  and the simulator's speed. Names ours.
    int mSpeed;               // 0x224
    bool mShowGameOver;       // 0x228  Wii +0x264, a byte: Draw shows "gameover". Name ours.
    int mGameOverStep;        // 0x22c  Update's step once mGameOver is set. Name ours.
    bool mTutorialDone;       // 0x230  set by KFTNotifyComplete. Name ours.
    UIReflow mReflow;         // 0x234  Wii +0x270
    u32 field_0x24c;
    int mSpeedIconDelay;      // 0x250  DisplayFastForwardState sets 6, Update counts it down and calls again
    int mSpeedIcon;           // 0x254  the speed the HUD shows: 1 fast, 2 very fast, 3 paused
    int mGameOver;           // 0x258

    H2DTarget();                                                   // 0x29E740
    virtual ~H2DTarget();                                          // 0x29EE60
    virtual void SetVariable(const char *name, const char *value); // 0x29F198
    virtual int GetVariable(const char *name);                     // 0x2BB8F8, a char *
    virtual void Update();                                         // 0x29F598
    virtual void Draw(ERC *rc);                                    // 0x29FEB0

    // Wii's name; inlined on PS2, where MODTarget is complete.
    inline void MOTInWarning(int bar) const;
    // Wii: TriggerGameOver, inlined on PS2.
    void TriggerGameOver() { mGameOver = 1; }
    // Wii: RewardMomentDialogClosed, inlined on PS2 (RMDTarget::UnloadDialog).
    void RewardMomentDialogClosed() { mRewardMomentClosed = true; }
    // A change below 0 plays the falling sound, above 0 the rising one; then both panels refresh.
    void RelationshipChangeOccured(int change);  // 0x2BBE58
    int CountModelessDialogs();                  // 0x2BBC38
    void CleanupModelessDialogs();               // 0x2BBC10
    void SpawnModelessDialog(UIDialog *dialog);  // 0x2BBBC8
    bool CloseSidePanels() const;                // 0x2BBA00, whether one was open
    void ACTCancelModeExited();                  // 0x2BBB10
    void SpawnIntroThoughtBalloon(UIDialog *dialog); // 0x2BBB68
    bool IsActionMenuFlashReady();               // 0x2BBE00
    bool ShouldH2DBeVisible() const;             // 0x2A0318, Wii's name
    void DisplayFastForwardState(int state);     // 0x2A0408, Wii's name
    void UpdateSpeedControls();                  // 0x2A0578, Wii's name
    void TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                 char *title, char *body, bool a, bool b, void (*callback)(int)); // 0x2BBBF0
    int EnableSpeedControls(bool enable);        // 0x2BBF30
    void AddActionSimSwitcher(const Interaction *action, const BString2 &name, u32 icon,
                              ERShader *shader, u32 insertGUID) const; // 0x2BBC88
    cXPerson *GetSimSwitcherPlayer();            // 0x2BBD00
    void ActivateSimSwitcher(); // 0x2BBCB0; SimInteractor::OnCommandRepeated
    // Wii's names. Declared for HUDTarget's forwarders; the end one is empty on both builds.
    void NotifyLotEndOccured();   // 0x2BBFF8
    void NotifyLotStartOccured(); // 0x2BC000
    void DeactivateSimSwitcher(); // 0x2BBCD8; SimInteractor::OnCommandReleased

    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID) const;
    void RemoveAllActions() const;                      // 0x2BBD50  Wii's name
    int IsActionQueueAvailable() const;                 // 0x2BBDF0  Wii's name
    void RemoveAction(const Interaction *action) const; // 0x2BBD28; ActionQueue::SetIconObject
};

#endif
