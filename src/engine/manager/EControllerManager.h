#ifndef ENGINE_MANAGER_ECONTROLLERMANAGER_H
#define ENGINE_MANAGER_ECONTROLLERMANAGER_H

#include "common/types.h"

#pragma interface

class EController;
struct EBtnToCmdAssoc;

// Wii: EControllerManager. PS2 vtable 0x501B20, slots in the Wii's order without the two for the
// remote's pointer.
class EControllerManager {
public:
    int mPlayerIndex;   // 0x00  the pad the player uses, -1 for none
    bool mPlayerMapped; // 0x04
    // vptr                0x08

    EControllerManager(); // 0x4110E8, the name list's "Init"
    virtual ~EControllerManager() {} // 0x411060
    virtual void Update();   // 0x411110
    virtual bool Init();     // 0x411100
    virtual void Shutdown(); // 0x411168
    virtual void Flush();    // 0x411258

    // Wii: one per pad; PS2 has two (Wii four).
    static EController *_ctrlPads[2]; // 0x50A758

    u32 GetPlayerControllerIndex();
    EController *GetController(int index);
    EController *GetPlayerController(); // 0x4111C0
    int FindActiveController();         // 0x4111F0: the first pad in use, or -1
    void MapControllerCommands(EBtnToCmdAssoc *table, int count); // 0x4112B8
    // Wii names, in the Wii's order: 0x411170 stores the index and a mapped flag, 0x411180
    // clears the flag, 0x411188 returns it.
    void MapPlayerToController(u32 index); // 0x411170
    void UnmapPlayer();                    // 0x411180
    bool GetPlayerMapped();                // 0x411188
};

// Wii: _pCtrlMan, the one manager.
extern EControllerManager *_pCtrlMan; // 0x4A0680

#endif
