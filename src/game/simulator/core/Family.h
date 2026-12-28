#ifndef GAME_SIMULATOR_CORE_FAMILY_H
#define GAME_SIMULATOR_CORE_FAMILY_H

#include "common/types.h"

class InventoryItems;
class ReconBuffer;
class StringBuffer2;
class cXPerson;
class iResFile;

// Wii: FamilyMember. Only the GUID that RunOnAddTree reads.
class FamilyMember {
public:
    int mGUID; // 0x00  Wii: GetGUID

    FamilyMember() : mGUID(0) {}
    FamilyMember(int guid) : mGUID(guid) {} // Wii: __ct__12FamilyMemberFi (AddMember)
    int GetGUID() const { return mGUID; }
    inline void DoStream(class ReconBuffer *buffer, int version); // FamilyMemberStream.cpp
};

// Wii: Family, the interface FamilyImpl implements. Its vtable (0x4BBB68) has the destructor
// (0x249178) in slot 0 and __pure_virtual in every other slot. The slot names come from the
// Wii's __vt__10FamilyImpl, whose 51 entries line up one for one with the PS2's FamilyImpl
// vtable (0x4BB9C0), which tools/verify_vtables.py checks. Return types are proven where a
// matched body or caller uses the value; the others follow FamilyImpl's bodies.
class Family {
public:
    virtual ~Family() {}                                     // 0
    virtual void CreateFamilyInLot();                       // 1
    virtual void RemoveFamilyFromLot();                     // 2
    virtual void AddMember(int guid);                       // 3
    virtual void RemoveMember(int guid);                    // 4
    virtual void RemoveAllMembers();                        // 5
    virtual int MyDoCommand(s16 a, int b);                  // 6
    // GenericSimCall 0x37 passes over a family while this is non-zero.
    virtual int CountMembers();                             // 7
    virtual FamilyMember *GetIndexedMember(int index);      // 8
    virtual int GetResfileStorageId(s16 id);                // 9
    virtual FamilyMember *GetMemberByGUID(int guid);        // 10
    virtual int TestMember(const cXPerson *person) const;   // 11
    virtual int TestMember(int guid) const;                 // 12
    virtual int LoadFamily(iResFile *file, int id);         // 13
    virtual int SaveFamily(iResFile *file, int id);         // 14
    virtual void ClearFamily();                             // 15
    virtual void DoStream(ReconBuffer *buffer, int a);      // 16
    virtual void GetName(StringBuffer2 *name);              // 17
    virtual void SetName(const StringBuffer2 *name);        // 18
    virtual void GetExportName(StringBuffer2 *name);        // 19
    // Neighborhood::GetFamily compares it.
    virtual s32 GetNumber();                                // 20
    virtual void SetNumber(int value);                      // 21
    virtual s32 GetHouseNumber();                           // 22
    virtual void SetHouseNumber(int value);                 // 23
    virtual s32 GetCreationOrder();                         // 24
    virtual void SetCreationOrder(int value);               // 25
    virtual int GetFunds();                                 // 26
    virtual void SetFunds(int value);                       // 27
    virtual u32 GetPetPoints();                             // 28
    virtual void SetPetPoints(int value);                   // 29
    virtual s32 GetHouseValue();                            // 30
    virtual void SetHouseValue(int value);                  // 31
    // GenericSimCall 5 adds it to the simulator's funds when two families merge.
    virtual int GetNetWorth();                              // 32
    virtual int GetFriendCount();                           // 33
    virtual void SetFriendCount(int count);                 // 34
    virtual void SetFriendCountDirty(bool dirty);           // 35
    virtual void SetHasPhone(bool a);                       // 36
    virtual int GetHasPhone();                              // 37
    virtual void SetHasBaby(bool a);                        // 38
    virtual int GetHasBaby();                               // 39
    virtual void SetJustMovedIn(bool a);                    // 40
    virtual int GetJustMovedIn();                           // 41
    virtual void SetIsFreeplay(bool a);                     // 42
    virtual int GetIsFreeplay();                            // 43
    virtual void SetHasFinishedCaf(bool a);                 // 44
    virtual int GetHasFinishedCaf();                        // 45
    virtual InventoryItems *GetInventory();                 // 46
    virtual int GetStatValue(int index) const;              // 47
    virtual int GetStatRef(int index, const s16 **ref);     // 48
    virtual s16 FindInstancedFamilyMember();                // 49
    virtual bool ShouldSerializeMotives();                  // 50
};

#endif
