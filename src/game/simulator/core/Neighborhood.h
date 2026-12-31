#ifndef GAME_SIMULATOR_CORE_NEIGHBORHOOD_H
#define GAME_SIMULATOR_CORE_NEIGHBORHOOD_H

#pragma interface

#include "common/BitFlags.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/utility/StackString.h"
#include "game/simulator/core/Commander.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/LotHelper.h"
#include "game/simulator/core/PersistentData.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/utility/BString.h"
#include "game/simulator/utility/StringBuffer2.h"

class ObjSelector;

// Wii: tRelationshipType, what Neighbor::RelCountsAsRel asks about a relationship. The names
// of the values aren't known; RelCountsAsRel has which count as which.
enum tRelationshipType {
    kRelationshipAny = 0
};

// Wii: Interests, the fourteen interest values in a Sim's person data.
class Interests {
public:
    static void SetInterests(s16 *personData); // 0x2016F0
};

// Wii: Neighbor. Only what the decompiled code reads is declared so far.
class Neighbor {
public:
    // Wii: the relationship flags of a pet, read by MotiveEffects::CalcRelationshipModifier.
    static const int kMasterBit; // 0x4B9ACC
    static const int kMineBit;   // 0x4B9AD0
    static const int kPackBit;   // 0x4B9AD4

    int mPersDataVersion;   // 0x00  Wii: GetLatestPersDataVersion's 9 goes here when it is saved
    s16 mID;                // 0x04
    int field_0x8;          // 0x08  the argument of Family's membership test
    ObjSelector *mSelector; // 0x0c
    class RelMatrix *mRelations; // 0x10
    u32 pad_0x14;           // 0x14
    class cXPerson *mPerson; // 0x18  Wii: GetPerson
    // Kept by RecalculateRelationshipData: relationships of type 6 and of type 2. Names ours.
    s16 mFriendCount;       // 0x1c
    s16 mType2Count;        // 0x1e
    int mDirty;             // 0x20
    StackString<64> mName;  // 0x24  the selector's short file name; name ours
    s16 mPersonData[0x32];  // 0x6c  scopes 0x34 to 0x39
    Motives mMotives;       // 0xd0
    u8 pad_0x194[0];        // 0x194, what AddNewNeighbor allocates

    Neighbor(); // 0x250C88
    // Inlined in AddNewNeighbor.
    inline Neighbor(s16 id, ObjSelector *selector);
    void *operator new(u32 size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void InitDefaultValues(); // 0x202F30
    // Wii: how well this one knows the other, from the relationship row: 2 to 9.
    int CalculateRelationshipLevel(Neighbor *other) const;       // 0x202058
    static int CalculateRelationshipLevel(int value, int flags); // 0x201F08
    void RecalculateRelationshipData();                          // 0x201DE0
    // Wii's names. The range of relationship values for each level, and what memory 5 and 6 must
    // reach for a lover and a crush; GatherRelationshipLevelValues reads them.
    static int sRelationshipLevelMin[10]; // 0x5B8598
    static int sRelationshipLevelMax[10]; // 0x5B8C80
    static int sCrushMemoryThreshold;     // 0x50A6F0
    static int sLoverMemoryThreshold;     // 0x50A6F4

    Family *GetFamily();
    void DoStream(class ReconBuffer *buffer, int version); // 0x201A90  Wii's name
    void LoadFromCharacter(class ENeighborhoodCustomChar &character); // 0x202330  Wii's name
    void SaveToCharacter(class ENeighborhoodCustomChar &character);   // 0x202900  Wii's name
    int GetGUID() const; // 0x250DE0, Wii's name (FamilyImpl::RemoveFamilyFromLot)
    int GetGUIDInline() const { return field_0x8; } // ObjectModule::SelectPlayerSims
    // Wii: GetSimType and the tests on it, in the Wii's order (0x2513A8 to 0x2513F0). Person
    // data 0x2C: 1 chimp, 2 cat, 3 and 4 dogs, 5 boar.
    int GetSimType() const;
    // GetSimType's body: the tests below inline it.
    int GetSimTypeInline() const { return mPersonData[0x2c]; }
    bool IsPet() const;
    bool IsPetInline() const
    {
        int type = GetSimTypeInline();
        return type >= 2 && type <= 4;
    }
    bool IsDog() const;
    bool IsCat() const;
    bool IsChimp() const;
    bool IsBoar() const;
    int CountRelationshipsOfType(int type, bool charactersOnly) const;
    s16 *GetPersonDataArray() { return mPersonData; }
    s16 GetID() const { return mID; }
    // Wii keeps it as a function; PS2 inlines it (KBXTarget::SetVariable).
    ObjSelector *GetSelector() const { return mSelector; }
    // Wii: SetNeighborPersonData (0x251430) and GetNeighborPersonData, which PS2 inlines.
    void SetNeighborPersonData(int index, s16 value);
    void SetNeighborPersonDataInline(int index, s16 value) { mPersonData[index] = value; }
    s16 GetNeighborPersonData(int index) const { return mPersonData[index]; }
    // Wii: IsGhost, inlined on PS2 (SWSTarget::InitSimSwitcher).
    bool IsGhost() { return ((u16)GetNeighborPersonData(0x2a) >> 2) & 1; }
    // Wii: SetIsGhost(bool), inlined on PS2. Bit 2 of word 0x2A is the ghost flag IsGhost reads.
    void SetIsGhost(bool ghost)
    {
        if (ghost)
            SetNeighborPersonData(0x2a, GetNeighborPersonData(0x2a) | 4);
        else
            SetNeighborPersonData(0x2a, GetNeighborPersonData(0x2a) & ~4);
    }

    // The game has this as a function (0x250DE8) and also inlines it in InterpValue. An inline
    // function's copy lands in a linkonce section, so the inline body has its own name.
    inline Family *GetFamilyInline();

    // Wii: TranslasteToNewNeighborPersonDataIndex. -1 is a field that doesn't exist, and the
    // second argument is ignored on PS2, where this is one table lookup.
    // Wii: bit 6 of word 0x2A, set by InitDefaultValues.
    void SetJustCreated(bool created)
    {
        if (created)
            SetNeighborPersonData(0x2a, GetNeighborPersonData(0x2a) | 0x40);
        else
            SetNeighborPersonData(0x2a, GetNeighborPersonData(0x2a) & ~0x40);
    }

    static int TranslateIndex(int index, bool toNew);
    static s8 sIndexTable[];
    static bool IsValidField(s16 index) { return TranslateIndex(index, false) != -1; }

    ~Neighbor();
    // What `delete` comes to where the game has the destructor inlined.
    static void DestroyInstance(Neighbor *neighbor)
    {
        if (neighbor) {
            RelMatrix::DestroyInstance(neighbor->mRelations);
            MainHeap()->Free(neighbor);
        }
    }
    // Wii: Neighbor::operator delete, inlined on PS2.
    void operator delete(void *block) { MainHeap()->Free(block); }
    // Wii: IsCharacter, made from a selector with a Sim description.
    bool IsCharacter();
    inline bool IsCharacterInline(); // Neighborhood.cpp
    // Value 1 of the relationship row for id: flag bits, 0 while the row is shorter than two.
    // GetMiscRelFlags has a copy (0x250F58) and is inlined in the tests below, so the inlined
    // body has its own name.
    int GetMiscRelFlags(s16 id) const;
    inline int GetMiscRelFlagsInline(s16 id) const;
    // Wii: GetMiscRelFlag, inlined on PS2: one flag of this neighbour's row for another.
    inline bool GetMiscRelFlag(const Neighbor *other, int flag) const;
    // Flag 0x10 between two people; 1 when other is a dog this one owns; 1 for a cat; 2 when
    // other is a dog in this one's pack (pets can belong to a pack).
    bool IsMarriedTo(Neighbor *other) const;
    bool IsMasterTo(Neighbor *other) const;
    bool IsMineTo(Neighbor *other) const;
    bool IsPackTo(Neighbor *other) const;
    // Value 0 of the row for the other neighbour, false and 0 when there is no row.
    bool GetRelationship(const Neighbor *other, int &value) const;
    bool GetRelationshipById(int id, int &value) const;
    void SetSimType(PersistentData::tSimType type);
    // Wii: GetRelations and GetLatestPersDataVersion, out of line (0x250DD0, 0x250DD8).
    RelMatrix *GetRelations() const;
    static int GetLatestPersDataVersion();
    // Whether a relationship of type rel counts for query: 0 counts everything, 1 and 5
    // nothing, 3 counts 2 and 3, 6 counts 6 to 9, and the others only themselves.
    static bool RelCountsAsRel(tRelationshipType rel, tRelationshipType query);
    // Marks the Sim's model for rebuilding when bit 0 or 1 of changed is set. False when the
    // neighbour has no Sim description, no person or no ESim.
    bool UpdateSimModel(BitFlags<u32> changed);
};

inline int Neighbor::GetMiscRelFlagsInline(s16 id) const
{
    int flags;
    if (mRelations->GetArraySize(id) > 1)
        flags = mRelations->GetValue(id, 1);
    else
        flags = 0;
    return flags;
}
inline bool Neighbor::GetMiscRelFlag(const Neighbor *other, int flag) const
{
    return (GetMiscRelFlagsInline(other->mID) & flag) != 0;
}

// Wii: NeighborList, the neighbours by ID; a removed one leaves a null.
class NeighborList : public eastl::vector<Neighbor *, eastl::allocator> {
public:
    ~NeighborList() { DeleteAll(); }
    void DeleteAll(); // 0x203430
};

class Neighborhood;

// Wii: pNeighborhood__5Globs, read through GetNeighborhood__Fv, which the PS2 build inlines.
class Globs {
public:
    enum TransitionType { };
    static Neighborhood *pNeighborhood;
    static class House *pHouse;
    static class EGlobal *pEORGlobals; // 0x50A6A8  Wii: GetEORGlobals
    static class EORCheats *pEORCheats; // 0x50A6E8  Wii: GetEORCheats
    static class cSoundPlayer *pSound; // 0x50A694  Wii: GetSoundPlayer
    static class WeatherManager *pWeatherManager; // 0x50A6A4  Wii: GetWeatherManager
    static struct LightingParameters *pLightingParameters; // 0x50A6E4  Wii: GetLightingParameters
    static int s_handlingPlacementObject; // 0x4924BC  Wii's name: a build tool moves the object
    static class NghResFile *pNghResFile; // 0x4924B8  Wii: GetNghResFile

    void Startup();  // 0x1EF428  Wii's name
    void Shutdown(); // 0x1EF588
};
extern Globs *globs; // 0x4924B4  Wii's name

// Wii: Neighborhood. Its vptr comes after the fields, at 0x21ec.
class Neighborhood {
public:
    NeighborList mNeighbors;   // 0x00
    s16 mVars[0x24];           // 0x10  scope 0x22
    StackString2<32> mName;    // 0x58  name ours
    eastl::vector<int, eastl::allocator> mHouses; // 0xa0  lot numbers
    eastl::vector<Family *, eastl::allocator> mFamilies; // 0xb0
    // The house number of the lot being played: GetFamilyNetWorth counts the live lot's values
    // for the family whose house it is. Our name.
    int mCurrentHouse;         // 0xc0
    // A GoalUnlock: its inline destructor stores GoalUnlock's vptr (0x4BC0B0) in ~Neighborhood.
    GoalUnlock mGoals;         // 0xc4
    // Wii: GetEventFlag(0) reads the first and GetEventFlag(1) the second. Names ours.
    BitFlags<u32> mEventFlags;     // 0x14c
    BitFlags<u32> mMoreEventFlags; // 0x150
    // Save writes it as neighborhood variable 0x23 for the save and then puts that back. Name ours.
    s16 field_0x154;           // 0x154  Wii +0x158
    s16 pad_0x156;             // 0x156
    // A SimCache (game/SimCache.h; Wii: GetSimCache). This header can't include that one: it
    // brings in SAnimator2.h, whose CallFabsf clashes with RayManipulator.cpp's. Neighborhood.cpp
    // destroys it.
    u32 mSimCache[0xa];        // 0x158
    // Wii +0x188: which lots use which data set. ObjectModule::Save reaches it through
    // Neighborhood's ResetFlagsForLot and FlagDatasetForLot, both inlined on PS2.
    LotHelper mLotHelper;      // 0x180
    u32 pad_0x2188[0x18];      // 0x2188
    int mLastTransitionTime;   // 0x21e8  Wii: SetLastTransitionSimulatorTime, a GameTime's seconds

    Neighborhood();          // 0x203510
    virtual ~Neighborhood(); // 0x203650, slot 0 of the vtable (0x4BC090)
    virtual s16 GetStackObjectValue(int id, s16 data, const s16 **ref);


    int GetHouseNumber(); // 0x251EB0  mCurrentHouse
    // Wii's names; inlined on PS2 (ObjectModule::Save).
    void ResetFlagsForLot(int lot) { mLotHelper.ResetFlagsForLot(lot); }
    void FlagDatasetForLot(u32 guid, int lot, bool used) { mLotHelper.FlagDatasetForLot(guid, lot, used); }
    void DoStream(class ReconBuffer *buffer, int version); // 0x204408  Wii's name
    void Unload();                                 // 0x203868  Wii's names
    int Load(class NghResFile *file);              // 0x203970
    int GetHouseInfo(class NghResFile *file, int house, struct HouseInfo *info); // 0x251BC8  Wii's name
    int Save(class NghResFile *file, int version); // 0x204220
    int SaveHouse(class NghResFile *file);         // 0x2063A8  (SaveGameTarget::PerformSaveGame)
    // Wii's name: what a tree reads about a neighbour. ref, when given, is cleared.
    int GetNeighborData(s16 id, s16 data, const s16 **ref); // 0x204DA0
    // Wii's name. House::LoadFile's result, which BGExec_LoadHouse drops.
    int LoadHouse(class NghResFile *file, int lot, Globs::TransitionType type); // 0x205D20
    // Wii's name. Its callers reach the goals through the interface's slots.
    IGoalUnlock *GetGoalAndUnlockData() { return &mGoals; }
    Neighbor *FindNeighborByID(int id);
    Neighbor *FindNeighborByGUID(int guid); // 0x2515B8
    inline Neighbor *FindNeighborByGUIDInline(int guid); // Neighborhood.cpp
    Neighbor *FindNeighborByType(const ObjSelector *selector); // 0x251608
    inline Neighbor *FindNeighborByTypeInline(const ObjSelector *selector); // NeighborhoodPersistentData.cpp
    void RemoveNeighborRelationships(Neighbor *neighbor);       // 0x251648
    inline void RemoveNeighborRelationshipsInline(Neighbor *neighbor); // Neighborhood.cpp
    ObjSelector *GetNeighborSelector(int id);                   // 0x2516E8
    Neighbor *AddNewNeighbor(ObjSelector *selector);            // 0x2047D0
    int AddNewCharacter(Neighbor **neighbor, bool a);           // 0x251980, 0 when it worked
    void RemoveNeighbor(Neighbor *neighbor);                    // 0x204B38
    int DeleteCharacter(Neighbor *neighbor);                    // 0x2057E0, 0 when it worked
    int RemoveFamily(Family *family);                           // 0x2054F8, 0 when it worked
    void UpdateFamilyNumbers();                                 // 0x204108
    int GetNextUnusedFamilyNum();                               // 0x205048
    int MoveIn(Family *family, int house, bool justMovedIn);    // 0x251B28, 0 when it worked
    static bool compareHouses(const int &a, const int &b);      // 0x251DF0
    void GetLotPosition(int lot, int *x, int *y);               // 0x251EB8
    bool GetEventFlag(int index);                               // 0x251EF8
    void SetEventFlag(int index, bool value);                   // 0x251F38
    int RemoveFromFamily(Neighbor *neighbor, bool a); // GenericSimCall 6: 0 when it worked
    int AddToFamily(Neighbor *neighbor, Family *family); // 0x2055D8, 0 when it worked
    Family *MakeNewFamily(bool freePlay, int number);    // 0x205250, our name
    // Wii: MakeNewFreePlayFamily(int), inlined on PS2 (GenericSimCall 4 and 0x37). Defined after
    // GetFamilyInline's body, or GCC 2.95 calls an out-of-line copy of that instead of inlining.
    inline Family *MakeNewFreePlayFamily(int number);
    void SetNeighborhoodVar(int index, s16 value) { mVars[index] = value; }
    // Wii: GetNeighborhoodVar, inlined on PS2 (Save).
    s16 GetNeighborhoodVar(int index) const { return mVars[index]; }
    int GetNumFamilies();
    void UpdateInstanceVisitorTypes(); // 0x206608, Wii's name
    // Wii: GetSimCache; SequenceManager::StartSequence calls it where the Wii does.
    class SimCache *GetSimCache(); // 0x251AE8
    int GetFamilyFriendsCount(Family *family); // 0x2519F0, Wii's name (FamilyImpl::GetFriendCount)
    void UpdateFamilyFriendsCount(Family *family); // 0x205928, Wii's name
    int GetFamilyNetWorth(Family *family);     // 0x251A28, Wii's name (FamilyImpl::GetNetWorth)
    // Wii: Get/SetTotalAspirationPoints, inlined in TryBudget. Variables 12 and 13 hold the
    // points below and above 10,000, like the lot's funds in cSimulator's globals 13 and 14.
    int GetTotalAspirationPoints() const; // 0x251AF0
    int GetTotalAspirationPointsInline() const { return mVars[12] + mVars[13] * 10000; }
    void SetTotalAspirationPoints(int points)
    {
        if (points > 999999)
            points = 999999;
        mVars[12] = points % 10000;
        mVars[13] = points / 10000;
    }
    int GetNumberOfPeopleOnIslands(); // 0x205AA0  Wii's name: characters in families 1 to 7
    Family *GetFamilyByIndex(int index);

    Family *GetFamily(int number);        // 0x2517A8  Wii's names, by PreGameSetupState::Startup
    Family *GetFamilyInHouse(int house);  // 0x251828
    // MakeNewFreePlayFamily's own copy, under another name: the inline above is not defined here.
    Family *MakeNewFreePlayFamilyOutOfLine(int number); // 0x2518D8
    Family *GetFamilyInline(int number); // Wii GetFamily(int), inlined in GenericSimCall 5
    void SavePersistentData(class cXPerson *person);
    void LoadPersistentData(class cXPerson *person); // 0x204960
    int GetNumNeighborHouses() { return mHouses.size(); }
    int GetNeighborHouseByIndex(int index)
    {
        if ((unsigned int)index >= mHouses.size())
            index = mHouses.size() - 1;
        return mHouses[index];
    }

    // The ID of the first neighbour after this one, or 0.
    s16 GetNextNeighborID(s16 id); // 0x251738
    s16 GetNextNeighborIDInline(s16 id)
    {
        while ((unsigned int)id < mNeighbors.size()) {
            id++;
            if (mNeighbors[id - 1])
                return id;
        }
        return 0;
    }

    // The game has this as a function and also inlines it in InterpValue.
    // TryRelationship2's form of the lookup: two separate tests line up better there than one.
    Neighbor *FindNeighborByIDJoined(int id)
    {
        if (id <= 0)
            return 0;
        if (mNeighbors.size() < (unsigned int)id)
            return 0;
        Neighbor *result = mNeighbors[id - 1];
        // An assert with its body compiled out: Wii still reads the ID and throws it away. The
        // comparison is what keeps the load in $v0 and a copy of it (SelectPlayerSims).
        if (result && result->GetID() != id) {
        }
        return result;
    }
    Neighbor *FindNeighborByIDInline(int id)
    {
        if (id <= 0 || mNeighbors.size() < (unsigned int)id)
            return 0;
        Neighbor *result = mNeighbors[id - 1];
        if (result && result->GetID() != id) {
        }
        return result;
    }
};

// Wii: House, the lot being played. A Commander (vtable 0x4BB900), so its first 0x10 bytes
// are the command list link, a word, the ID and the vtable pointer.
class House : public Commander {
public:
    class Family *mFamily; // 0x10  Wii: SetFamilyToNull, inlined on PS2
    BString mName;         // 0x14  streamed by DoStream; LoadFile empties it first. Name ours.

    House(); // 0x24BF38
    void Initialize();                                  // 0x24C048
    void Destroy();                                     // 0x1F4CF8
    void SetLotSize(int x, int y);                      // 0x1F4DB0
    int LoadFile(class iResFile *file, int *version);   // 0x1F4EB0
    void DoStream(class ReconBuffer *buffer, int version); // 0x24C2B8
    inline int SaveFile(class iResFile *file); // NeighborhoodSave.cpp: SaveHouse inlines it
    void SetFamilyToNull() { mFamily = 0; }
    void ComputeAndStoreLotData();
    void RefreshHouse();
    inline void RefreshHouseInline(); // House.cpp
    void EnterLiveMode();
    void PrepareForBudgetWindow();

    virtual ~House();                          // 0x24BFA8
    virtual int DoCommand(s16 command, int arg); // 0x1F5110
    virtual class Family *GetFamily();
    // Both ask whether the person belongs to the current house's family.
    virtual bool IsNative(class cXPerson *person);
    virtual bool IsResident(class cXPerson *person);
};

// Wii: GetHouse, inlined on PS2.
inline House *GetHouse()
{
    return Globs::pHouse;
}

inline Neighborhood *GetNeighborhood()
{
    return Globs::pNeighborhood;
}

// The family with this number, or null.
inline Family *Neighborhood::GetFamilyInline(int number)
{
    for (Family **i = mFamilies.begin(); i != mFamilies.end(); ++i) {
        if ((*i)->GetNumber() == number)
            return *i;
    }
    return 0;
}

inline Family *Neighbor::GetFamilyInline()
{
    int count = GetNeighborhood()->GetNumFamilies();
    for (int i = 0; i < count; i++) {
        Family *family = GetNeighborhood()->GetFamilyByIndex(i);
        if (family->TestMember(field_0x8))
            return family;
    }
    return 0;
}

#endif
