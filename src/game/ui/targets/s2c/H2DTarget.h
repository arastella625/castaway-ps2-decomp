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
    // Wii: IncPause, static; SequenceManager::StartSequence calls it with true.
    static void IncPause(bool a);     // 0x2BB960
    static int s_PauseCount;          // 0x4997EC, name ours
    // The UI objects the HUD owns; the destructor deletes each through its vtable. PS2 offsets
    // here are Wii's less 0x1C. Names ours where Wii gives none.
    u32 pad_0x88;
    UIObjectBase *field_0x8c; // 0x8c  Wii +0xA8
    ActionMenu *mActionMenu;  // 0x90  Wii +0xAC
    u32 pad_0x94;
    UIObjectBase *field_0x98; // 0x98
    UIObjectBase *field_0x9c; // 0x9c
    class ACTTarget *mAction; // 0xa0  Wii +0xBC, the action queue. Name ours.
    UIObjectBase *field_0xa4; // 0xa4
    UIObjectBase *field_0xa8; // 0xa8
    UIObjectBase *field_0xac; // 0xac
    class SWSTarget *mSimSwitcher; // 0xb0  Wii +0xCC. Name ours.
    UIObjectBase *field_0xb4; // 0xb4  Wii +0xD0
    u32 pad_0xb8[4];
    bool mRewardMomentClosed; // 0xc8  Wii +0xE1, a byte: RewardMomentDialogClosed sets it
    u32 pad_0xcc;
    u32 mFilter;              // 0xd0  Wii +0xEC, the Apt viewer's button filter id
    u32 pad_0xd4[7];
    UISimulatorSupport::TutorialGUIManager mTutorial; // 0xf0  Wii +0x104
    u32 pad_0x20c[0xa];
    UIReflow mReflow;         // 0x234  Wii +0x270
    u32 pad_0x24c[3];
    int mGameOver;           // 0x258

    virtual ~H2DTarget();                                          // 0x29EE60
    virtual void SetVariable(const char *name, const char *value); // 0x29F198
    virtual int GetVariable(const char *name);                     // 0x2BB8F8, a char *
    virtual void Update();                                         // 0x29F598
    virtual void Draw(ERC *rc);                                    // 0x29FEB0

    // Wii: TriggerGameOver, inlined on PS2.
    void TriggerGameOver() { mGameOver = 1; }
    // Wii: RewardMomentDialogClosed, inlined on PS2 (RMDTarget::UnloadDialog).
    void RewardMomentDialogClosed() { mRewardMomentClosed = true; }
    void RelationshipChangeOccured(int change);
    int CountModelessDialogs();
    // Shows a tutorial dialog the first time its index is asked for.
    bool TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                 char *title, char *text, bool a, bool b, void (*callback)(int)); // 0x2BBBF0
    void CleanupModelessDialogs();
    void ActivateSimSwitcher(); // 0x2BBCB0; SimInteractor::OnCommandRepeated
    // Wii's names. Declared for HUDTarget's forwarders; the end one is empty on both builds.
    void NotifyLotEndOccured();   // 0x2BBFF8
    void NotifyLotStartOccured(); // 0x2BC000
    void DeactivateSimSwitcher(); // 0x2BBCD8; SimInteractor::OnCommandReleased

    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID) const;
    void RemoveAction(const Interaction *action) const; // 0x2BBD28; ActionQueue::SetIconObject
};

#endif
