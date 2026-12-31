#ifndef GAME_SIMULATOR_CORE_LOT_H
#define GAME_SIMULATOR_CORE_LOT_H

// The vtables stay external symbols, so the rebuild links to the game's copies.
#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/utility/IRect.h"

class CTilePt;
namespace Weather {
struct DamageEvent;
}


// Wii: Room and RoomManager.
class Room {
public:
    // Read by cXObject::CalcArmorAgainstDamage: an enclosed room shelters from damage type 0
    // (half of it without a roof), a roofed one from type 1 and the skin amount.
    int mEnclosed;   // 0x00
    int mRoofed;     // 0x04
    u16 mID;         // 0x08  Wii: GetRoomID
    u16 field_0xa;   // 0x0a
    eastl::vector<CTilePt, eastl::allocator> mTiles;         // 0x0c  Wii: GetTileList
    eastl::vector<EVec3, eastl::allocator> field_0x1c;       // 0x1c
    eastl::vector<PenaltyRect, eastl::allocator> mPartition; // 0x2c  Wii: ClearPartition empties it
    int mUsed;       // 0x3c  Wii: Used(), inlined in RoomManager::AllRoomsScoreChanged
    EVec3 mIntensityScale;   // 0x40  Wii: SetRoomIntensityScale; 1, 1, 1 to start with
    int mIntensityScaled;    // 0x4c  Wii: a byte the same function sets
    f32 field_0x50;          // 0x50
    int field_0x54;  // 0x54  twice the area: GetArea halves it
    int field_0x58;  // 0x58
    // Wii's CollectObjectStats fills these: objects, two sums of lights, two of score, objects that
    // add score, and two kinds of object.
    int field_0x5c[8]; // 0x5c
    int field_0x7c;  // 0x7c
    int field_0x80;  // 0x80
    f32 mBasicScore; // 0x84  Wii: BasicScore(), inlined here
    f32 mAmbientLight; // 0x88  GetAmbientLight returns it, or 0.8 when one of the tests holds
    int mDirty;      // 0x8c  Wii: SetDirty(bool), inlined; a word on PS2
    int mOutsideKnown; // 0x90  IsOutside has worked out mOutside (Wii: a byte at 0x8d)
    int mOutside;      // 0x94  Wii: a byte at 0x8e
    // GetAmbientLight's tests; Wii has bytes at 0x8f and 0x90 and words at 0x98 and 0x9c.
    int field_0x98;  // 0x98  SetOverheadLights sets it; cleared by the constructor
    int field_0x9c;  // 0x9c  set: the light is 0.8 whatever the rest says
    int field_0xa0;  // 0xa0  the constructor's third argument
    int field_0xa4;  // 0xa4
    int field_0xa8;  // 0xa8  a count; GetAmbientLight wants it above 0

    // Wii: the second argument is a RoomManager *, which is kept but not used.
    Room(u16 id, class RoomManager *manager); // 0x1B9BB0
    ~Room();                                  // 0x1B9C40
    static void operator delete(void *room);
    void Clear();                             // 0x1B9DC8
    u16 GetRoomID() const { return mID; } // Wii's name
    // Wii: ClearPartition, inlined on PS2 (RoomManager::ClearRoomPartitions).
    void ClearPartition() { mPartition.clear(); }
    void SetRoomIntensityScale(EVec3 scale)
    {
        mIntensityScale = scale;
        mIntensityScaled = 1;
    }
    int IsOutside();                  // 0x1BA7E8
    void CollectTileStats(const CTilePt &tile); // 0x1BA238
    void CollectObjectStats(class ObjectIterator it); // 0x1BA590
    void ComputeRoom();               // 0x1B9E70  Wii's name
    int GetPeopleCount();             // 0x1BA910
    void SetOverheadLights(bool on);  // 0x1E0000
    f32 GetAmbientLight() const;         // 0x1E00D0  the interpreter's room light (temp 0x17)
    f32 GetAmbientLightMultiplier();     // 0x1BA990  Wii's name; EHouse's room lights
    int GetArea();
    int IsTileInRoom(const CTilePt &tile); // 0x1DFF90
};

// Wii: eastl::map<u16, Room *>, an rbtree. PS2 inlines begin, end and the iterators' compare,
// and calls find, the iterator's constructors, * and ++ out of line. Names are ours.
struct RoomMapEntry {
    u16 first;     // 0x00  the room ID
    Room *second;  // 0x04
};
struct RoomMapIterator {
    void *mpNode;

    RoomMapIterator();                 // 0x1E5A58
    RoomMapIterator(void *node);       // 0x1E5630
    // Declared, as EASTL's is: it makes find return through a hidden pointer, as the game does.
    RoomMapIterator(const RoomMapIterator &other) : mpNode(other.mpNode) {}
    RoomMapEntry &operator*() const;   // 0x1E5688
    RoomMapIterator &operator++();     // 0x1E5A68
    bool operator!=(const RoomMapIterator &other) const { return mpNode != other.mpNode; }
};
// Wii: the map's const_iterator. The code is the iterator's, at addresses of its own. It has no
// copy constructor: the game keeps these in registers until their address is taken, which puts
// them above the EVec3s in the frame (RoomManager::SetRoomIntensityScale).
struct RoomMapConstIterator {
    const void *mpNode;

    RoomMapConstIterator();                  // 0x1E5620
    RoomMapConstIterator(const void *node);  // 0x17BF68
    RoomMapConstIterator(const RoomMapIterator &other); // 0x1E5640
    const RoomMapEntry &operator*() const;   // 0x17BEC0
    RoomMapConstIterator &operator++();      // 0x1E5650
    RoomMapConstIterator operator++(int);    // 0x17BF78
    bool operator!=(const RoomMapConstIterator &other) const { return mpNode != other.mpNode; }
    bool operator!=(const RoomMapIterator &other) const { return mpNode != other.mpNode; }
};
struct RoomMap {
    u32 pad_0x0;
    void *mAnchorRight;  // 0x04  the anchor node: end()
    void *mAnchorLeft;   // 0x08  begin()
    void *mAnchorParent; // 0x0c
    u32 mAnchorColor;    // 0x10
    u32 mSize;           // 0x14

    RoomMapIterator find(const u16 &key); // 0x1E5A98
    RoomMapIterator begin() { return RoomMapIterator(mAnchorLeft); }
    RoomMapIterator end() { return RoomMapIterator(&mAnchorRight); }
    RoomMapConstIterator begin() const { return RoomMapConstIterator(mAnchorLeft); }
    RoomMapConstIterator end() const { return RoomMapConstIterator(&mAnchorRight); }
};

class RoomManager {
public:
    RoomMap mRooms;    // 0x00
    u32 pad_0x18;
    u32 mDiagonals[0x6]; // 0x1c  a map from a tile to its two DiagonalNodes (ResolveDiagonal)
    u32 pad_0x34;
    int mDirty;        // 0x38  Wii: a byte the room-change functions set
    int mLightsReady;  // 0x3c  Wii: a byte; ComputeRooms has called InitLights
    f32 mOutsideScore; // 0x40
    f32 mOutsideObjectScore; // 0x44  the outdoor rooms' basic scores added up

    RoomManager();                       // 0x1B8C00
    ~RoomManager();                      // 0x1B8CA8
    // Wii: CreateInstance and DestroyInstance, inlined on PS2 (House::Initialize, Destroy).
    static RoomManager *CreateInstance() { return new RoomManager; }
    static void DestroyInstance(RoomManager *manager) { delete manager; }
    static RoomManager *sRoomMgr;
    // Wii: a static function returning sRoomMgr, inlined on PS2 (cXPerson::Place).
    static RoomManager *GetRoomManager() { return sRoomMgr; }

    Room *GetRoom(u16 id);     // 0x1DFEA0
    // Wii's name, inlined on PS2 (GoalUnlock::CheckBook6): the highest ID of a room indoors.
    u16 GetMaxRoomId()
    {
        u32 last = 0;
        RoomMapConstIterator it;
        for (it = mRooms.begin(); it != mRooms.end(); ++it) {
            Room *room = (*it).second;
            if (room && room->mUsed && !room->IsOutside()) {
                u16 id = (*it).first;
                last = id > last ? id : last;
            }
        }
        return last;
    }
    // Wii's name, inlined on PS2 (WallManipulator::PreviewNRooms).
    const RoomMap &GetRoomCollection() const { return mRooms; }
    // Wii: the last two are Room::Sides. Declared for InteractorModule::GetRoomIdFromPoint.
    int ResolveDiagonal(const class CTilePt &tile, Room **a, Room **b, int *sideA, int *sideB); // 0x1B9498
    void ResetRoomManager();             // 0x1B97A0
    void RoomScoreChanged(int id);       // 0x1DFCA8
    void RoomLightingChanged(int id);    // 0x1DFD10
    void RoomLightingChangedInline(int id) // Room::SetOverheadLights has it inlined
    {
        RoomMapIterator it = mRooms.find(id);
        if (it != mRooms.end()) {
            (*it).second->mDirty = 1;
            mDirty = 1;
        }
    }
    // Wii's names. The rooms whose lights are scaled: all but `id` when `others` is set, or `id`
    // alone. The second scales one colour of the three.
    static void SetRoomIntensityScale(int id, bool others, f32 scale);                 // 0x1B9898
    static void SetRoomIntensityColorScale(int id, bool others, int colour, f32 scale); // 0x1B9998
    // Wii's name, inlined on PS2.
    static Room *GetRoom(RoomMapConstIterator it) { return (*it).second; }
    inline Room *GetRoomInline(u16 id);  // GetRoom's body, in RoomTiles.cpp
    int GetNumRooms() const
    {
        int count = 0;
        for (RoomMapConstIterator it = mRooms.begin(); it != mRooms.end(); it++) {
            Room *room = GetRoom(it);
            if (room->mUsed && !room->IsOutside())
                count++;
        }
        return count;
    }
    void ChangeLightingGroup(u16 id, u16 group); // 0x1B9AD8
    void AllRoomsLightingChanged();      // 0x1DFD78
    void AllRoomsScoreChanged();         // 0x1DFE08
    void ComputeRooms();                 // 0x1B8DC8
    void InitLights();                   // 0x1DFF68  Wii's name; empty
    void ClearRoomPartitions();          // 0x1B96F0
    void UpdateRooms();                  // 0x1DFF28

    f32 GetRoomEnvironmentScore(u16 id)
    {
        Room *room = GetRoom(id);
        if (room) {
            if (room->IsOutside())
                return mOutsideScore;
            return room->mBasicScore;
        }
        return 0.0f;
    }
};

// Wii: VALIDROOMID. IDs from 0xFFFB up are not rooms.
inline bool VALIDROOMID(u16 id) { return id <= 0xfffa; }

// Wii: GetRoomManager, a function. PS2 keeps the manager in a global next to gFixedWorld
// and pEORGlobals; InterpValue reads the static sRoomMgr instead.
extern RoomManager *gRoomManager; // 0x50A698
inline RoomManager *GetRoomManager() { return gRoomManager; }

// Wii: ECTRL_CMD, a controller command. Only 0 (none) has a name here; TryListenForInput maps
// its input numbers 1 to 6 onto commands 5, 6, 1, 2, 3 and 4.
enum ECTRL_CMD { ECTRL_CMD_NONE = 0 };

// Wii: GameTime. Its constructor and SetToCurrentTime are out of line.
class GameTime {
public:
    static const s16 DaysInAMonth;    // 0x4B6706  Wii's names
    static const s16 MonthsInAYear;   // 0x4B6708
    static const s16 HoursInADay;     // 0x4B670C
    static const s16 MinutesInAnHour; // 0x4B670E
    static const s16 SecondsInAMinute; // 0x4B6710
    // Wii's names: when a new game starts, 1 January 2000 at 9:00.
    static const s16 GameStartYear;   // 0x4B6730
    static const s16 GameStartMonth;  // 0x4B6732
    static const s16 GameStartDay;    // 0x4B6734
    static const s16 GameStartHour;   // 0x4B6736
    static const s16 GameStartMinute; // 0x4B6738
    static const s16 GameStartSecond; // 0x4B673A
    static const int SecondsInAnHour; // 0x4B6714  Wii's name (WeatherManager::GetDamageEvents)
    static const s16 EpochMonth;  // 0x4B6726  Wii's name (WeatherManager::ChooseNewWeatherState)
    static const s16 EpochDay;    // 0x4B6728
    static const s16 EpochHour;   // 0x4B672A
    static const s16 EpochMinute; // 0x4B672C
    static const s16 EpochSecond; // 0x4B672E
    GameTime();              // 0x1E3128
    // With a copy constructor the class is always in memory, and two in blocks of their own
    // share a stack slot (LotManager::SetTimeSinceLastLotExit).
    GameTime(const GameTime &other); // 0x1E3138
    void SetToCurrentTime(); // 0x1C20D8
    int GetSecondsSinceEpoch() const { return mSeconds; }
    // Wii core2: the rest of the class, in core2/GameTime.cpp.
    enum {
        kSecondsPerDay = 86400,
        kSecondsPerMonth = 28 * kSecondsPerDay,
        kSecondsPerYear = 12 * kSecondsPerMonth
    };
    GameTime(const int &seconds); // 0x1E3148
    void SetTime(s16 year, s16 month, s16 day, s16 hour, s16 minute, s16 second); // 0x1E3158
    void AddTime(s16 years, s16 months, s16 days, s16 hours, s16 minutes, s16 seconds); // 0x1E31F8
    void GetTimeParts(s16 &year, s16 &month, s16 &day, s16 &hour, s16 &minute,
        s16 &second); // 0x1E3290
    int GetDeltaSeconds(GameTime later); // 0x1E3338
    f32 GetTimeInHours();                // 0x1C2170  Wii's name
    // Wii keeps it as a function; PS2 inlines it (WeatherManager::GetDamageEvents).
    bool operator>=(const GameTime &other) const { return mSeconds >= other.mSeconds; }
    bool operator<(const GameTime &other) const { return mSeconds < other.mSeconds; }
    // Wii: a function, inlined on PS2 (CasSceneInGame::Reload).
    GameTime &operator=(const int &seconds)
    {
        mSeconds = seconds;
        return *this;
    }
    static GameTime Now();               // 0x1E3348
    static GameTime GetGameStartTime();  // 0x1E3380  Wii's name
    // Wii keeps it as a function; PS2 inlines it (WeatherManager::SetWaitTimes).
    GameTime operator+(const int &seconds) const
    {
        GameTime sum(*this);
        sum.mSeconds += seconds;
        return sum;
    }

    // Wii's name; PS2 inlines it. Night is before 6 and after 18 o'clock. Values: 0 day, 1 the
    // hour from 18, 2 night, 3 the hour from 6.
    static int ComputeTimeOfDay(int hour)
    {
        if (hour < 6)
            return 2;
        if (hour < 7)
            return 3;
        if (hour < 18)
            return 0;
        if (hour <= 18)
            return 1;
        return 2;
    }

    int mSeconds; // 0x00
};

// Wii: cSimulator. Reached through a global on PS2.
class EController;

// A Commander: the first 0x10 bytes are Commander's, its vtable pointer at +0xC.
class cSimulator : public Commander {
public:
    void NotifySimOfCancel(); // 0x1E1200
    void DoStream(class ReconBuffer *buffer, int version); // 0x1BEBE8  Wii's name
    // Wii: cSimulator::ListenPacket, an object listening for a controller command for a Sim.
    // 0x14 bytes: the Wii's two flag bytes are 4-byte bools here.
    struct ListenPacket {
        u16 mListenerID;    // 0x00
        u16 mSimID;         // 0x02
        ECTRL_CMD mCommand; // 0x04
        u16 mInput;         // 0x08
        bool mOn;           // 0x0c  its command is in the controller filter (TurnOnEvent)
        bool mRemoved;      // 0x10  removed while the listeners were being walked
    };

    eastl::vector<ListenPacket, eastl::allocator> mListeners; // 0x10
    // While set, a removed listener is only marked (mRemoved); the vector stays as it is.
    bool mDispatching; // 0x20  Wii: a byte
    // The Sim whose listeners have their commands in the filter: AddListener turns a new one on
    // when it is this Sim's. Cleared when the last listener goes. Our name.
    u16 mListenSimID;  // 0x24  Wii 0x22
    u16 pad_0x26;      // 0x26
    int mListeningForInput; // 0x28  Wii: a byte at 0x24
    int mListenCount;  // 0x2c  commands turned on (Wii 0x28)
    u32 mListenerFilter; // 0x30  the controller filter's handle, 0 for none (Wii 0x2c)
    int mFilterStopped; // 0x34  ListenForInputs took the filter away for a pause (Wii: a byte at 0x30). Our name
    s16 mGlobals[0x30]; // 0x38  scope 6
    f32 field_0x98;    // 0x98  Wii +0x94; Pause clears it
    // Wii: GetSpeedMultiplier, what cGZSnd sets a voice's pitch to.
    f32 GetSpeedMultiplier() const { return field_0x98; }
    // Wii: GetMode, simulator global 0x13. Mode 1 is the budget window's "leave the figures".
    s16 GetMode() const { return mGlobals[0x13]; }
    // Wii: GetSpeed, simulator global 0x10 (cGZSndSys::Update).
    int GetSpeed() const { return mGlobals[0x10]; }
    int mTicks;        // 0x9c  Wii: GetTicks
    f32 field_0xa0;    // 0xa0  Wii 0x9c: Resume clears it
    // Wii +0xa0: the frame time to put back, -1 when none is kept (RestoreTrueDt).
    f32 mTrueDt;       // 0xa4
    class PassiveInfluenceSystem *mPassiveInfluence; // 0xa8
    int mLotValue;     // 0xac  Wii: GetLotValue (Wii 0xa8)
    int mArchValue;    // 0xb0  Wii: GetArchValue (Wii 0xac)
    int mObjectsValue; // 0xb4  Wii: GetObjectsValue (Wii 0xb0)
    int mFunds;        // 0xb8  Wii: GetFunds
    u32 field_0xbc;    // 0xbc
    int mLotDataset;   // 0xc0  the lot whose datasets are held, 0 for none (Wii 0xbc). Our name.
    int field_0xc4;    // 0xc4  counted up by command 0x83 when its argument equals it (Wii 0xc0)
    int field_0xc8;    // 0xc8
    GameTime mGameTime; // 0xcc  Wii: GetCurrentGameTime
    // Wii: five flag bytes at 0xcc. The first and third pause the simulator (IsPausedAtAll);
    // the fourth keeps it from counting as stopped (IsStopped).
    int field_0xd0;    // 0xd0
    int field_0xd4;    // 0xd4
    int field_0xd8;    // 0xd8
    int field_0xdc;    // 0xdc
    int field_0xe0;    // 0xe0

    cSimulator();          // 0x1E0738
    virtual ~cSimulator(); // 0x1E07E8
    void Init();           // 0x1BEAB8
    void Simulate();       // 0x1BF008  Wii's name
    bool SimulateOneTick(); // 0x1BEF10  Wii's names, all three
    bool TickAllObjects();  // 0x1BF1B8
    void ListenForInputs(); // 0x1BFB40  Wii's name
    void CheckForEvent(ListenPacket &packet); // 0x1E1000  Wii's name
    void UpdateGameTime(s16 seconds, bool &timeOfDay, bool &lotData); // 0x1BF480
    // Wii's names. The first is out of line once, for Resume.
    bool IsPausedAtAll() const
    {
        if (field_0xd0)
            return true;
        if (field_0xd8)
            return true;
        return mGlobals[0x11] != 0;
    }
    bool IsPausedAtAllOutOfLine() const; // 0x1DB320
    bool IsStopped() const
    {
        if (field_0xdc)
            return false;
        return field_0xc4 != 0;
    }
    // Wii's name: stores the time of day a clock hour is in.
    void CheckForGameTimeChangeThresholds(bool timeOfDay, bool lotData); // 0x1E0968
    void ApplyInitalObjectDepreciation();                                // 0x1E0A08  Wii's spelling
    void PreLoadLotDataset(int lot);                                     // 0x1E0AB0  Wii's name
    void PostDelRefLotDataset();                                         // 0x1E0B68  Wii's name
    // Wii: the same six shorts: year, month, day, hour, minute, second.
    void SetGameTime(s16 year, s16 month, s16 day, s16 hour, s16 minute, s16 second); // 0x1E0D60
    void ApplyGlobalDamage(const Weather::DamageEvent &event);           // 0x1E1230  Wii's name
    void NotifyBuildModeObjects(int mode);                               // 0x1E12A8  Wii's name
    // Wii's names: globals 0 and 4.
    int GetTimeOfDay() const { return mGlobals[4]; }
    int ComputeTimeOfDay() const { return GameTime::ComputeTimeOfDay(mGlobals[0]); }
    // Wii's names. The cheats go into globals 0x2e and 0x20 as well as back to the caller.
    int GetPlayerCheatsValue(); // 0x1E0C10
    void RestoreTrueDt();       // 0x1E0948
    // Wii: cSimulator::SimSpeed. Our names for the values; 0 is normal speed.
    enum SimSpeed { kSpeedThirty = -3, kSpeedFive = -2, kSpeedHalf = -1, kSpeedNormal = 0 };
    // Wii's names, both inlined on PS2 (DoStream).
    int IsValidSpeed(int speed) { return speed <= 0 && speed >= -3; }
    void SetSpeed(SimSpeed speed)
    {
        mGlobals[0x10] = speed;
        UpdateSpeed();
        field_0xa0 = 0.0f;
    }
    f32 TranslateSpeedToFloat(SimSpeed speed); // 0x1E0CD8
    EController *GetPlayersController(); // 0x1E11D0: a member, TurnOnEvent passes this
    void StartListenerFilter();                 // 0x1E1118
    void StopListenerFilter();                  // 0x1E1178
    void RemoveAllListeners();                  // 0x1BFA30
    // Commands 0x83 and 0x87 return 1; any other returns 0.
    virtual int DoCommand(s16 command, int arg); // 0x1E0890
    void SetFunds(int funds); // 0x1E0E98
    int GetFunds() const;     // 0x1E0E90, out of line in GetSimulatorFunds
    PassiveInfluenceSystem *GetPassiveInfluenceSystem() { return mPassiveInfluence; }
    // Wii keeps these three as functions; Neighborhood::GetFamilyNetWorth inlines them.
    int GetLotValue() { return mLotValue; }
    int GetArchValue() { return mArchValue; }
    int GetObjectsValue() { return mObjectsValue; }
    void SetObjectsValue(int value) { mObjectsValue = value; } // Wii's names, both inlined on PS2
    void SetArchValue(int value) { mArchValue = value; }
    // Wii: RemoveAllForListener, the pending events an object was listening for.
    void RemoveAllForListener(u16 listenerID); // 0x1BF890
    // Wii: AddListener and RemoveListener, an object listening for a controller command on
    // behalf of a Sim (TryListenForInput).
    int AddListener(u16 listenerID, u16 simID, ECTRL_CMD command, u16 input);     // 0x1BF5E0
    void RemoveListener(u16 listenerID, u16 simID, ECTRL_CMD command, u16 input); // 0x1BF708
    // Wii's names: the packet's command into or out of the controller filter. 1 when it is in
    // the wanted state, 0 without a controller.
    int TurnOnEvent(ListenPacket &packet);  // 0x1E0EF0
    int TurnOffEvent(ListenPacket &packet); // 0x1E0F88
    void AddFunds(int amount) { SetFunds(mFunds + amount); }
    // Wii: SetMode and Pause, inlined on PS2 (ChangeHouseDemolishHouse::Update). The Wii's
    // mode (+0x58) and pause flags (+0x54) are simulator globals 0x13 and 0x11 here.
    void SetMode(s16 mode) { mGlobals[0x13] = mode; }
    // Wii: the same; inlined on PS2 (LotManager::SetTimeSinceLastLotExit).
    void SetTimeLotLastLoaded(s16 minutes, s16 hours)
    {
        mGlobals[0x25] = minutes;
        mGlobals[0x26] = hours;
    }
    void Resume(); // 0x1E08F8, Wii's name
    // Wii's names. The first is inlined on PS2 (LotManager::PerformLotToLotTransition).
    const GameTime &GetCurrentGameTime() const { return mGameTime; }
    void SetGameTime(class GameTime time); // 0x1E0DF0
    void UpdateSpeed(); // 0x1E0C50, Wii's name
    // Wii: the same; inlined on PS2 (CasSimRenderer's constructor). Create-a-Sim runs at
    // normal speed.
    void SetSpeedForCASandCAP();
    void Pause()
    {
        mGlobals[0x11] |= 1;
        field_0x98 = 0.0f;
    }

    bool GetGlobalRef(s16 index, const s16 **ref)
    {
        if (index < 0 || index >= 0x30 || index == 3 || index == 0x2e || index == 0x20 || index == 0xb)
            return false;
        *ref = &mGlobals[index];
        return true;
    }

    s16 GetGlobal(s16 index)
    {
        if (index == 0x2e)
            return 0;
        return mGlobals[index];
    }
    // Wii: SetGlobal, inlined on PS2 (House::LoadFile).
    void SetGlobal(s16 index, s16 value) { mGlobals[index] = value; }
};

extern cSimulator *gSimulator;

inline cSimulator *GetSimulator()
{
    return gSimulator;
}

// One lot's entry in LotManager. Wii reads the flags as a 16-bit value.
struct LotEntry {
    u16 mFlags;    // 0x00  bit 0: visited, bit 1: has a tiki
    u16 pad_0x2;
    int mExitTime; // 0x04  seconds, when the tribe last left; when it first came, before that
};

// Wii: LotToLotTransition, the graph of the ways between lots. It has no fields.
class LotToLotTransition {
public:
    static void Initialize(); // 0x1FD608
    // Wii's name. The search CanSimGetToLot runs. `path` gets the ways' numbers, then a 0; the
    // energy, hours and hygiene are the whole trip's.
    bool BuildTransitionList(u8 from, u8 to, s16 id, s16 &energy, float &hours, s16 *hygiene,
        u8 *path); // 0x1FDD30
    // Wii's name: the cost of one way, read from portal_sg's tables by its number.
    void GetTransitionCost(s8 way, s16 simID, s16 &energy, float &hours, s16 &hygiene); // 0x24FEA8
    static u8 GetTransitionEnd(s16 way);                  // 0x24FE48  Wii's name
    static void UpdateAvailability(class Neighbor *neighbor); // 0x1FDC50  Wii's name

    enum { kNumTransitions = 0x48 };

    // Wii: LotToLotTransition::Transition, one way between two lots. Initialize fills the
    // array from the portal's semi-global constant tables; each field names its table. The
    // array needs the whole struct before it, or the compiler takes it for unaligned.
    struct Transition {
        s16 mHours;        // 0x00  table 0x2002
        s16 mHygiene;      // 0x02  table 0x2003
        s16 mEnergy;       // 0x04  table 0x2004
        s16 field_0x6;     // 0x06  table 0x2006
        s16 field_0x8;     // 0x08  table 0x2007
        s16 mMinBody;      // 0x0a  table 0x2008, the body skill the discount needs
        s16 mBodyDiscount; // 0x0c  table 0x2009, taken off the energy
        u8 mFromLot;       // 0x0e  table 0x2000
        u8 mToLot;         // 0x0f  table 0x2001
        u8 mID;            // 0x10  1 to 71, this entry's number plus one
        int mAvailable;    // 0x14  UpdateAvailability

        bool IsAvailable() const;
    };
    struct LotNode; // these three are defined in LotToLotTransition.h
    static Transition *FindTransition(Transition *transitions, u8 id);
    static LotNode *FindLotNode(LotNode *nodes, u8 lot);

    static Transition m_Transitions[kNumTransitions];
    static bool m_Initialized;
};

// Wii: LotManager. It is made the first time it's asked for.
class LotManager {
public:
    LotEntry mLots[0x1b];  // 0x00
    s16 mHomeTiki;         // 0xd8
    u8 mTransitions[0x48]; // 0xda  UnlockEverything writes all 0x48
    u8 pad_0x122[2];
    LotToLotTransition *mTransition; // 0x124  the lot graph CanSimGetToLot searches

    LotManager();
    inline void DoStream(class ReconBuffer *buffer, int version); // NeighborhoodStream.cpp

    static LotManager *s_LotManager;

    static LotManager *Instance()
    {
        if (s_LotManager == 0)
            s_LotManager = new LotManager;
        return s_LotManager;
    }

    // The mask as an int argument keeps the AND with -2 that a plain &= ~1 on a u8 loses.
    static int ClearFlag(int flags, int mask) { return flags & ~mask; }

    // With the mask as an argument the test stays an AND and a compare, not a shift.
    static bool TestFlag(u32 flags, u32 mask) { return (flags & mask) != 0; }

    s16 WhereIsHomeTiki() const { return mHomeTiki; }

    // GenericSimCall 0x17, inlined there: every lot visited, and bits 0 to 2 set on every
    // transition.
    void UnlockEverything()
    {
        for (int i = 0; i < 0x1b; i++)
            mLots[i].mFlags |= 1;
        for (int i = 0; i < 0x48; i++)
            mTransitions[i] |= 7;
    }

    // These three return the flag, not a bool: their callers compare with zero.
    int HasLotBeenVisited(s16 lot) const
    {
        if (lot <= 0 || lot > 0x1b)
            return 0;
        return mLots[lot - 1].mFlags & 1;
    }

    int IsTransitionOpen(int id, bool both) const
    {
        if (id <= 0 || id >= 0x48)
            return 0;
        u8 flags = mTransitions[id - 1];
        if (both)
            return TestFlag(flags, 1) && TestFlag(flags, 2);
        return flags & 1;
    }

    // GenericSimCall 0x40, which has this inline: a lot never visited can't be reached.
    bool CanSimGetToLot(s16 id, s8 from, s8 to, s16 &steps, float &distance, u8 *path)
    {
        if (mTransition && HasLotBeenVisited(to)) {
            s16 a = 0;
            return mTransition->BuildTransitionList(from, to, id, steps, distance, &a, path);
        }
        return false;
    }
    bool CanSimGetToLotOutOfLine(s16 id, s8 from, s8 to, s16 &steps, float &distance,
        u8 *path); // 0x24FD60

    // Wii's name, inlined on PS2: when the tribe last left the lot, now if it never came.
    int GetEpochSecondsAtLastExit(s16 lot)
    {
        if (lot <= 0 || lot > 0x1b)
            return 0;
        if ((mLots[lot - 1].mFlags & 1) == 0) {
            GameTime now;
            now.SetToCurrentTime();
            mLots[lot - 1].mExitTime = now.GetSecondsSinceEpoch();
        }
        return mLots[lot - 1].mExitTime;
    }

    // Out-of-line copies and the functions PlanManager::SendNotification calls.
    static LotManager *InstanceOutOfLine(); // 0x24FBC0
    void EventHappened(s16 event);          // 0x1FC9F0  Wii's name
    void Reset();                           // 0x1FC830  Wii's name
    void LotEntered(s16 lot);               // 0x1FCCE8  Wii's name; PreGameSetupState::Startup calls it
    void TransitionUsed(s16 id);            // 0x24FCD0  Wii's name
    void SetTimeSinceLastLotExit();         // 0x1FCE78
    bool HasLotBeenVisitedOutOfLine(s16 lot) const; // 0x24FC48
    int DoesLotHaveTiki(s16 lot) const;     // 0x24FC80
    s16 WhereIsHomeTikiOutOfLine() const;   // 0x24FCB8
    void SetLotExitTimeNow();               // 0x24FD08
    // Wii's names, in LotManagerTravel.cpp: the clock, weather and damage of a trip.
    void PerformLotToLotTransition(s16 simID, s8 from, s8 to, s8 way); // 0x1FCF58
    void ApplyDamageOverTimeOnLotLoad(s8 lot);                         // 0x1FD1B8
    void UnlockEverythingOutOfLine();       // 0x24FDF8

    bool HasTransitionBeenUsed(s16 id) const
    {
        if (id <= 0 || id >= 0x48)
            return false;
        return TestFlag(mTransitions[id - 1], 4);
    }
};

#endif
