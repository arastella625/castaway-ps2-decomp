#ifndef GAME_SIMULATOR_CORE2_FAMILYIMPL_H
#define GAME_SIMULATOR_CORE2_FAMILYIMPL_H

#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/InventoryItems.h"

class ReconBuffer;

// Wii: FamilyImpl. Its vtable is 0x4BB9C0; every virtual is Family's, in Family's order (see
// Family.h). The destructor (0x249260) destroys the inventory, the member list and the name,
// which fixes their types; the members' names and the flag bits come from the Wii accessors.
class FamilyImpl : public Family {
public:
    BString2 mName;                                          // 0x04  GetName, SetName
    s32 mNumber;                                             // 0x08  -1 when not loaded
    s32 mHouseNumber;                                        // 0x0c  ClearFamily sets 0
    s32 mCreationOrder;                                      // 0x10
    s32 mFunds;                                              // 0x14  at most 999999
    s32 mPetPoints;                                          // 0x18  at most 999999
    s32 mHouseValue;                                         // 0x1c
    s32 mFriendCount;                                        // 0x20
    s32 mFriendCountDirty;                                   // 0x24  SetFriendCount clears it
    eastl::vector<FamilyMember, eastl::allocator> mMembers;  // 0x28  by GUID
    s32 mFlags; // 0x38  1 phone, 2 baby, 4 just moved in, 8 freeplay, 0x10 finished CAS
    InventoryItems mInventory;                               // 0x3c

    virtual ~FamilyImpl();
    void CreateFamilyInLot();
    void RemoveFamilyFromLot();
    void AddMember(int guid);
    void RemoveMember(int guid);
    void RemoveAllMembers();
    int MyDoCommand(s16 a, int b);
    int CountMembers();
    FamilyMember *GetIndexedMember(int index);
    int GetResfileStorageId(s16 id);
    FamilyMember *GetMemberByGUID(int guid);
    int TestMember(const cXPerson *person) const;
    int TestMember(int guid) const;
    int LoadFamily(iResFile *file, int id);
    int SaveFamily(iResFile *file, int id);
    void ClearFamily();
    void DoStream(ReconBuffer *buffer, int a);
    void GetName(StringBuffer2 *name);
    void SetName(const StringBuffer2 *name);
    void GetExportName(StringBuffer2 *name);
    s32 GetNumber();
    void SetNumber(int value);
    s32 GetHouseNumber();
    void SetHouseNumber(int value);
    s32 GetCreationOrder();
    void SetCreationOrder(int value);
    int GetFunds();
    void SetFunds(int value);
    u32 GetPetPoints();
    void SetPetPoints(int value);
    s32 GetHouseValue();
    void SetHouseValue(int value);
    int GetNetWorth();
    int GetFriendCount();
    void SetFriendCount(int count);
    void SetFriendCountDirty(bool dirty);
    void SetHasPhone(bool a);
    int GetHasPhone();
    void SetHasBaby(bool a);
    int GetHasBaby();
    void SetJustMovedIn(bool a);
    int GetJustMovedIn();
    void SetIsFreeplay(bool a);
    int GetIsFreeplay();
    void SetHasFinishedCaf(bool a);
    int GetHasFinishedCaf();
    InventoryItems *GetInventory();
    int GetStatValue(int a) const;
    int GetStatRef(int a, const s16 **b);
    s16 FindInstancedFamilyMember();
    bool ShouldSerializeMotives();

    int LoadByResID(iResFile *file, int id, int *a); // 0x1EED20, Wii's name (LoadFamily)
};
STATIC_ASSERT(FamilyImpl_size, sizeof(FamilyImpl) == 0x5c);

namespace eastl {
// EASTL 1.03's erase(position) for a class type: the rest move down one at a time through the
// generic copy loop (FamilyImpl::RemoveMember); vectors of pointers and shorts use memcpy.
template <>
inline FamilyMember *vector<FamilyMember, allocator>::erase(FamilyMember *position)
{
    FamilyMember *const next = position + 1;
    if (next < mpEnd)
        eastl::copy(next, mpEnd, position);
    --mpEnd;
    return position;
}
}

#endif
