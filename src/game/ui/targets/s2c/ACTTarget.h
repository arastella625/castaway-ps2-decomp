#ifndef GAME_UI_TARGETS_S2C_ACTTARGET_H
#define GAME_UI_TARGETS_S2C_ACTTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

class BString2;
class ERShader;
class Interaction;

// Wii: ACTTarget, the HUD's queue of actions. Only what H2DTarget forwards to it.
class ACTTarget : public UIObjectBase {
public:
    // Wii: ACTTarget::ACTRecord, a place in the queue. Only its widget is read here.
    struct ACTRecord {
        u32 pad_0x0[5];
        int mX;           // 0x14  Wii 0xC
        int mY;           // 0x18
        u32 pad_0x1c[5];
        const char *mIconName; // 0x30  the movie's icon the pictures below go on. Name ours.
    };

    u8 pad_0x88[0x68c - 0x88];
    ACTRecord *mCancelRecord;     // 0x68c  Wii 0x60C, the action the cancel cursor is on
    ACTRecord *mLastCancelRecord; // 0x690  Wii 0x610, the one it left. Names ours.

    void UpdateCancelModeWidgets(); // 0x296848
    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID); // 0x295E50
    void RemoveAction(const Interaction *action); // 0x2962C0
};

#endif
