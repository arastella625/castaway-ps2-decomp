#ifndef GAME_SIMULATOR_CORE_OBJECTMODULE_H
#define GAME_SIMULATOR_CORE_OBJECTMODULE_H

// The vtable stays an external symbol, so the rebuild links to the game's copy.
#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Commander.h"

class CTilePt;
class cXObject;
class cXPerson;
class RoutingSlot;

// Wii: ObjectModule. Holds every object in the world. Only what the decompiled code calls is
// declared so far. A Commander: the first 0x10 bytes are Commander's.
class ObjectModule : public Commander {
public:
    u32 pad_0x10;              // 0x0010
    int mRelationsDirty;       // 0x0014
    // One word per object ID (from 1): the idle status in the low half (GetIdleStatus loads
    // it with lh), SimFlag bits shifted up 16 in the high half. Wii's vector at 0x14; the
    // name is ours.
    eastl::vector<int, eastl::allocator> mSimFlags; // 0x0018
    cXObject *mFirst;          // 0x0028  the object list, linked through cXObject::mNext
    u32 pad_0x2c;              // 0x002c
    s16 mTileObjects[0x40][0x40]; // 0x0030
    // GenericSimCall 0xA and 0xB add and remove objects here. Buy and build are off while
    // anything is on it.
    eastl::vector<cXObject *, eastl::allocator> mModeBlockers; // 0x2030
    u32 pad_0x2040[4];         // 0x2040
    eastl::vector<cXPerson *, eastl::allocator> mPeople; // 0x2050
    u32 pad_0x2060[4];         // 0x2060
    RoutingSlot *mGlobalRoutingSlots;    // 0x2070
    RoutingSlot *mGlobalRoutingSlotsEnd; // 0x2074
    u32 pad_0x2078[2];         // 0x2078
    cXObject *mTutorialObject; // 0x2080
    u32 pad_0x2084;            // 0x2084
    eastl::vector<cXObject *, eastl::allocator> mObjects; // 0x2088
    cXObject *mSpecialObjects[0x10]; // 0x2098  numbered from 0x4000
    u32 pad_0x20d8;            // 0x20d8

    ObjectModule();                                       // 0x220308
    virtual ~ObjectModule();                              // 0x2452F0
    virtual int DoCommand(s16 command, int arg);          // 0x222D18
    void Init();                                          // 0x220F78
    void Destroy();                                       // 0x221168
    int Load(class iResFile *file);                       // 0x2205C8
    void KillObjectsOutsideBounds(int x, int y, int x2, int y2); // 0x2226E8
    void UpdateRooms(int room);                           // 0x222388
    cXObject *GetObjectFromID(int id);
    // The object ID on a tile, 0 off the 64 by 64 grid. The game also inlines it (the copy in
    // cXObjectPrims.cpp); Turn calls this one.
    s16 GetTileObjectID(const CTilePt &tile); // 0x255790
    void SetTileObjectID(const CTilePt &tile, s16 id); // 0x2557D8
    // Wii: SimFlag. Only the value cXObject::Error passes is known; the name is ours.
    // 2 and 8 from UpdateSimFlags: variable 0x3C (Wii: SimIndependent) and CanChooseAutonomously.
    enum SimFlag { kSimFlagIndependent = 2, kSimFlagError = 4, kSimFlagAutonomous = 8 };
    void SetSimFlag(int id, SimFlag flag, bool set); // 0x255688
    bool GetSimFlag(int id, SimFlag flag);           // 0x2556D0
    void CleanupPeople(cXObject *object);            // 0x255290  Wii's name; PS2 by PostLoad
    s16 MakeNewOutOfWorldObject(class ObjSelector *selector, s16 *a); // 0x2215D0

    // The game has this as a function and also inlines it in TryAnimate.
    cXObject *GetObjectFromIDInline(int id)
    {
        if (id <= 0 || (int)mObjects.size() < id)
            return 0;
        return mObjects[id - 1];
    }
    void ClearIdleStatus(int id);                         // 0x255588
    void BroadcastMessage(const char *treeName, int param); // 0x255308
    void UpdateWallAdjacencies();                         // 0x2553A8
    void InvalidateAllRoutes();                           // 0x255410
    bool IsSelectionSwitchingAllowed();                   // 0x2554B8
    bool IsValidObject(const cXObject *object);           // 0x255508
    void AdvanceSelectedPerson();                         // 0x255538
    cXPerson *GetSelectedPerson();                        // 0x255560
    void CreateNeighbor(class Neighbor *neighbor);        // 0x255818
    cXObject *GetObjectByGUID(int guid);                  // 0x221328, Wii's name
    cXPerson *GetPersonByGUID(int guid);                  // 0x254F20, Wii's name
    void KillObject(s16 id);                              // 0x221E70, Wii's name
    int GetNumObjectsOutOfLine();                         // 0x255890  Wii: GetNumObjects
    cXPerson *GetNextPerson(u16 id);                      // 0x2558D0
    void AddToKillQueue(s16 id, bool cleanupAll);
    int GetIdleStatus(int id);
    void SetIdleStatus(int id, int status);

    cXObject *GetTutorialObject() { return mTutorialObject; }
    cXObject *GetFirst() { return mFirst; }
    inline int GetNumGlobalRoutingSlots();
    inline RoutingSlot *GetGlobalRoutingSlot(int index);
    int GetNumPeople() { return mPeople.size(); }
    cXPerson *GetPeople(int index) { return mPeople[index]; }

    // The objects in the list by position, then the special ones.
    int GetNumObjects()
    {
        int special = 0;
        for (int i = 0; i < 0x10; i++) {
            if (mSpecialObjects[i])
                special++;
        }
        return mObjects.size() + special;
    }
    cXObject *GetObject(int index)
    {
        if ((unsigned int)(index - 0x4000) < 0x10)
            return mSpecialObjects[index - 0x4000];
        return mObjects[index];
    }

    // SetTutorialObject(0), as the game inlines it where the object is known to hold it.
    bool ClearTutorialObject()
    {
        if (mTutorialObject)
            mTutorialObject = 0;
        asm volatile("");
        return true;
    }

    // The tutorial belongs to one object at a time, and 0 releases it.
    bool SetTutorialObject(cXObject *object)
    {
        if (mTutorialObject && object)
            return false;
        if (mTutorialObject == object) {
            // Emits nothing. The game has two copies of this return, and without this our
            // compiler merges them. Whatever kept them apart in the original isn't known.
            asm volatile("");
            return true;
        }
        mTutorialObject = object;
        return true;
    }
    // The same as a function, which Cleanup calls. Defined in cXObject.cpp.
    bool SetTutorialObjectOutOfLine(cXObject *object); // 0x255478
    // Wii: KillAllObjects; ChangeHouseDemolishHouse::Update calls it where the Wii does.
    int KillAllObjects(); // 0x2224E0
};

extern ObjectModule *gObjectModule;

inline ObjectModule *GetObjectModule()
{
    return gObjectModule;
}

#endif
