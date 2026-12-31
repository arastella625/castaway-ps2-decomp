#ifndef GAME_SIMULATOR_CORE_OBJECTMODULE_H
#define GAME_SIMULATOR_CORE_OBJECTMODULE_H

// The vtable stays an external symbol, so the rebuild links to the game's copy.
#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/Neighborhood.h"

class CTilePt;
class cXObject;
class cXPerson;
class RoutingSlot;

// Wii: ObjectModule. Holds every object in the world. Only what the decompiled code calls is
// declared so far. A Commander: the first 0x10 bytes are Commander's.
class ObjectModule : public Commander {
public:
    int mInitialized;          // 0x0010  Init and Destroy; name ours
    int mRelationsDirty;       // 0x0014
    // One word per object ID (from 1): the idle status in the low half (GetIdleStatus loads
    // it with lh), SimFlag bits shifted up 16 in the high half. Wii's vector at 0x14; the
    // name is ours.
    eastl::vector<int, eastl::allocator> mSimFlags; // 0x0018
    cXObject *mFirst;          // 0x0028  the object list, linked through cXObject::mNext
    cXObject *mLast;           // 0x002c  the end of that list. Name ours
    s16 mTileObjects[0x40][0x40]; // 0x0030
    // GenericSimCall 0xA and 0xB add and remove objects here. Buy and build are off while
    // anything is on it.
    eastl::vector<cXObject *, eastl::allocator> mModeBlockers; // 0x2030
    eastl::vector<s16, eastl::allocator> mKillQueue; // 0x2040  IDs KillQueueFlush kills
    eastl::vector<cXPerson *, eastl::allocator> mPeople; // 0x2050
    eastl::vector<class cXPortal *, eastl::allocator> mPortals; // 0x2060
    eastl::vector<RoutingSlot, eastl::allocator> mGlobalRoutingSlots; // 0x2070
    cXObject *mTutorialObject; // 0x2080
    int mDeletingAll;          // 0x2084  1 while KillAllObjects deletes; name ours
    eastl::vector<cXObject *, eastl::allocator> mObjects; // 0x2088
    cXObject *mSpecialObjects[0x10]; // 0x2098  numbered from 0x4000
    int mKillingAll;           // 0x20d8  1 for all of KillAllObjects; name ours

    ObjectModule();                                       // 0x220308
    virtual ~ObjectModule();                              // 0x2452F0
    virtual int DoCommand(s16 command, int arg);          // 0x222D18
    void Init();                                          // 0x220F78
    void Destroy();                                       // 0x221168
    int Load(class iResFile *file);                       // 0x2205C8
    int Save(class iResFile *file);                       // 0x220408, Wii's name
    int KillObjectsOutsideBounds(int x, int y, int x2, int y2); // 0x2226E8
    // 0x223AA0. Wii's name: what the objects are worth, those an eviction deletes and the build
    // mode ones, and whether there is a phone (data 0x3B is 1), a baby's object (9) and
    // something from the catalogue indoors.
    void ComputeStats(int *objects, int *arch, bool *hasPhone, bool *hasBaby, bool *hasIndoors);
    void DoStream(class ReconBuffer *buffer, int version); // 0x2208F0  Wii's name
    void UpdateRooms(int level);                          // 0x222388
    cXObject *GetObjectFromID(int id);
    // Wii's names. The memories one neighbour has of another, by their IDs: only 3 and 7 are left,
    // read off the relationship, 7 when it applies and 0 when not. Setting one does nothing.
    int GetSimMemory(int from, int to, int memory);           // 0x1BE888
    int GetDominantMemory(int from, int to, int kind);        // 0x1BE9B8
    void SetSimMemory(int from, int to, int memory, int value); // 0x1E0730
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
    void killDemolishedObjects(class iResFile *file); // 0x220728
    void LoadGlobalRoutingSlots();                   // 0x2210A0
    inline void LoadGlobalRoutingSlotsInline();
    void KillQueueFlush();                           // 0x222260
    void UpdateSimObjects();                         // 0x222898
    void RemoveObject(cXObject *object);             // 0x223298
    int CheckIntegrity();                            // 0x2234D0
    void PostLoad(class iResFile *file, int version, Globs::TransitionType type); // 0x254CC8
    void SelectPlayerSims();                         // 0x254D58
    void DoReconObject(class ReconBuffer *buffer, cXObject **object); // 0x254DE0
    void DoReconPerson(class ReconBuffer *buffer, cXPerson **person); // 0x254E60
    inline void DoReconObjectInline(class ReconBuffer *buffer, cXObject **object);
    int PostSim(bool a);                             // 0x254F90
    void DayChanged();                               // 0x255008
    void UpdateInteractionInfluences();              // 0x255050
    bool IsFamilyMemberAwakeAndVisible();            // 0x2550D8
    void EnableBuyAndBuild(cXObject *object);        // 0x255190
    void ClearAwarenessOfObject(cXObject *object);   // 0x255210
    // 0x222EA0. Wii's name. Gives the object this ID, or the first free one when it is 0: from
    // 0x401 up in game state 2. 0x3FFF asks for a special one. The ID, or 0 if it is taken.
    int AddObject(cXObject *object, s16 id, bool atEnd);
    s16 MakeNewOutOfWorldObject(class ObjSelector *selector, s16 *a); // 0x2215D0
    // Wii: ConstructObject, a new object of the class its definition calls for.
    cXObject *ConstructObject(class ObjSelector *selector, class cXMTObject *leader); // 0x221460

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
    void KillOutOfWorldObject(s16 id, bool single);            // 0x221A30, Wii's name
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
    // Wii's names, inlined on PS2.
    int GetNumPortals() const { return mPortals.size(); }
    class cXPortal *GetPortal(int index) const { return mPortals[index]; }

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
