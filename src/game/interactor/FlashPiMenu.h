#ifndef GAME_INTERACTOR_FLASHPIMENU_H
#define GAME_INTERACTOR_FLASHPIMENU_H

#include "base/core/EContainerStream.h"

class ISimInstance;
class cXObject;

// Wii: FlashPiMenu, the pie menu. Only what DirectInteractor uses is declared; ActionMenu.cpp
// has its own view.
class FlashPiMenu {
public:
    // What direct control keeps in the menu, cleared by InitDirectControlData. Names ours.
    struct DirectControlData {
        int field_0x0; // 0x0
        int field_0x4; // 0x4
        int field_0x8; // 0x8
        int field_0xc; // 0xc

        void InitOutOfLine(); // 0x351558  Wii: the constructor; the same code. Name ours
        void Init()
        {
            field_0x0 = 0;
            field_0x4 = 0;
            field_0x8 = 0;
            field_0xc = 0;
        }
    };

    cXObject *mGoHereObject;          // 0x00  Wii +0x04: CleanupGoHereObject kills it. Name ours
    int field_0x4;                    // 0x04  ChooseAction sets it before it closes the menu
    DirectControlData mDirectControl; // 0x08  field_0x0 is the object direct control points at
                                      //       (the Switch functions pass it on)

    // vptr                              0x18

    // Wii: a function, inlined on PS2 (Player::Reset).
    FlashPiMenu() : mGoHereObject(0)
    {
        field_0x4 = 0;
        mDirectControl.InitOutOfLine();
    }
    virtual ~FlashPiMenu();

    void InitDirectControlData() { mDirectControl.Init(); }
    // Wii's name, inlined on PS2 (DirectInteractor::Update).
    bool IsExpandedMenuLocked() const { return mDirectControl.field_0x8; }
    int CreateObjectMenuFromObjList(TNodeList<ISimInstance *> &objects); // 0x324CB8
    int DirectControlCreateObjectMenuFromObjList(TNodeList<ISimInstance *> &objects, bool a, bool b, bool c); // 0x349418
    // Wii's names (game/unity), in src/game/FlashPiMenu.cpp.
    void SwitchToNextObject();     // 0x3492F8
    void SwitchToPreviousObject(); // 0x349358
    void SwitchToExpandedMenu();   // 0x3493B8
    void CleanupGoHereObject();    // 0x349500
    void BackedOutOfMenu();        // 0x349578
    inline void CleanupGoHereObjectInline(); // its body, in Die
    void CreateGoHereObjectForMenu();        // 0x325CC0
    int ChooseAction(cXObject *object, class Interaction *action, bool close); // 0x325F18
    void Die();                    // 0x325B60
    void AddObjectInteractionsToMenu(cXObject *object, bool a, bool b); // 0x324D78
    void CreateInteractionMenu(cXObject *object, class InteractionList &list); // 0x3250B0
    bool CreateMenuForGoHere(bool a); // 0x324B90
};

#endif
