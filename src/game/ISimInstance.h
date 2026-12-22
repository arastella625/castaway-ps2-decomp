#ifndef GAME_ISIMINSTANCE_H
#define GAME_ISIMINSTANCE_H

#include "common/types.h"
#include "game/level/EStorable.h"
#include "game/simulator/core2/TreeSim.h"

class ERLevel;
class cXObject;

// Wii: ISimInstance, the model of a simulator object on the lot, an EIStaticModel. Only what
// EIObjectMan uses is declared. The first slots are EStorable's; the unnamed ones aren't read.
class ISimInstance : public EStorable {
public:
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    virtual void Slot13();
    virtual void Slot14();
    virtual void Slot15();
    virtual void Slot16();
    virtual void Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void GetPos(EVec3 &pos);                       // +0xf8
    virtual void Slot32();
    virtual void Slot33();
    virtual void Slot34();
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    virtual bool HasInteractions();                        // 0x338498  +0x138
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void RemoveSubModelsFromHouse(ERLevel *level); // +0x188
    virtual void PropigateFlagsToSubModels();              // 0x3435A8  +0x190
    virtual void Slot51();
    virtual void CleanupStuff(ERLevel *level);             // +0x1a0
    virtual void SetOutOfWorld();                          // 0x3435C0
    virtual void StartBurp();                              // 0x3435C8
    virtual int GetTreeType();                             // 0x3435D0  +0x1b8

    u8 pad_0x4[0x37c];
    IBaseSimInstance *BaseSimInstance() { return (IBaseSimInstance *)mBaseSimInstance; }
    // The IBaseSimInstance part: ReOrientHouse calls through its vtable.
    u32 mBaseSimInstance[4]; // 0x380
    cXObject *mObject;       // 0x390  Wii: GetXOb
    u32 mFlags;              // 0x394  Wii +0x370, the highlight bits among others

    void SetHighlight(u32 mask, bool on); // 0x34D498  Wii's name: sets or clears bits of mFlags
    int GetIsPerson(); // 0x34D4C0, Wii's name
};

#endif
