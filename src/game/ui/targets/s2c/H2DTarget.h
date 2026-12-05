#ifndef GAME_UI_TARGETS_S2C_H2DTARGET_H
#define GAME_UI_TARGETS_S2C_H2DTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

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
    u8 pad_0x88[0x8];
    ActionMenu *mActionMenu; // 0x90  Wii +0xAC
    u32 pad_0x94[0x71];
    int mGameOver;           // 0x258

    virtual ~H2DTarget();                                          // 0x29EE60
    virtual void SetVariable(const char *name, const char *value); // 0x29F198
    virtual int GetVariable(const char *name);                     // 0x2BB8F8, a char *
    virtual void Update();                                         // 0x29F598
    virtual void Draw(ERC *rc);                                    // 0x29FEB0

    // Wii: TriggerGameOver, inlined on PS2.
    void TriggerGameOver() { mGameOver = 1; }
    void RelationshipChangeOccured(int change);
    int CountModelessDialogs();
    void CleanupModelessDialogs();

    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID) const;
};

#endif
