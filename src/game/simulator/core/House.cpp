#define COMMANDER_INLINE inline
#include "game/simulator/core/Neighborhood.h"

#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/cXPerson.h"

extern const s16 kSimulatorResourceID; // 0x4924C4
extern const s16 kHouseResourceID;     // 0x4924C6

// RefreshHouse's body: SetLotSize inlines it.
inline void House::RefreshHouseInline()
{
    GetRoomManager()->AllRoomsScoreChanged();
    GetFixedWorld()->ComputeRooms(0);
    GetRoomManager()->ComputeRooms();
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

// 0x24A7E0. Wii: GetFamily, slot 2 of House's vtable.
Family *House::GetFamily()
{
    return mFamily;
}

// 0x24C0E8. Wii: RefreshHouse, the rooms and the lot's figures again after the house changed.
void House::RefreshHouse()
{
    GetRoomManager()->AllRoomsScoreChanged();
    GetFixedWorld()->ComputeRooms(0);
    GetRoomManager()->ComputeRooms();
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

// 0x24C148. Wii: IsNative.
bool House::IsNative(cXPerson *person)
{
    Family *family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
        return true;
    return false;
}

// 0x24C1B8. Wii: IsResident, the same test.
bool House::IsResident(cXPerson *person)
{
    Family *family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
        return true;
    return false;
}

// 0x24C228. Wii: EnterLiveMode.
void House::EnterLiveMode()
{
    GetRoomManager()->ClearRoomPartitions();
    GetRoomManager()->AllRoomsScoreChanged();
    GetRoomManager()->ComputeRooms();
    GetObjectModule()->InvalidateAllRoutes();
    ComputeAndStoreLotData();
}

// 0x24C280. Wii: PrepareForBudgetWindow. Mode 1 keeps the figures as they are.
void House::PrepareForBudgetWindow()
{
    if (GetSimulator()->GetMode() != 1)
        ComputeAndStoreLotData();
}

// 0x24BF38. Wii: House's constructor.
House::House()
{
    mFamily = 0;
}

// 0x24BFA8. Wii: ~House.
House::~House()
{
    Destroy();
}

// 0x24C048. Wii: Initialize, which builds the world, the simulator, the objects and the rooms.
void House::Initialize()
{
    cFixedWorld::CreateTheWorld();
    gSimulator = new cSimulator;
    gObjectModule = new ObjectModule;
    GetSimulator()->Init();
    GetObjectModule()->Init();
    mFamily = GetNeighborhood()->GetFamily(0);
    gRoomManager = RoomManager::CreateInstance();
}

// 0x1F4CF8. Wii: Destroy, the reverse of Initialize.
void House::Destroy()
{
    RoomManager::DestroyInstance(GetRoomManager());
    gRoomManager = 0;
    if (GetObjectModule()) {
        GetObjectModule()->Destroy();
        delete gObjectModule;
        gObjectModule = 0;
    }
    delete gSimulator;
    gSimulator = 0;
    mFamily = 0;
    cFixedWorld::DestroyTheWorld();
}

// 0x1F4DB0. Wii: SetLotSize. Objects outside the new size are killed first; command 0x97 tells
// everyone once the size has changed.
void House::SetLotSize(int x, int y)
{
    if (x != GetFixedWorld()->GetXSize() || y != GetFixedWorld()->GetYSize()) {
        GetObjectModule()->KillObjectsOutsideBounds(0, 0, x, y);
        if (GetFixedWorld()->SetSize(x, y, true)) {
            RefreshHouseInline();
            GlobalDispatchInline(0x97, 0);
        }
    }
}

// 0x1F4EB0. Wii: LoadFile, a saved lot: the simulator's globals ('SIMI'), this ('HOUS'), the
// world and the objects. The speed (global 0x14) is kept across the load, global 9 is cleared,
// and the version of the simulator's data goes to *version.
int House::LoadFile(iResFile *file, int *version)
{
    int simVersion;
    int houseVersion;
    s16 saved = GetSimulator()->GetGlobal(0x14);
    if (ReconLoadObject(GetSimulator(), file, 0x53494D49, kSimulatorResourceID, &simVersion)) {
        ReconLoadObject(GetSimulator(), file, 0x53494D49, 0, 0);
        simVersion = 0;
    }
    GetSimulator()->SetGlobal(0x14, saved);
    mName = "";
    ReconLoadObject(this, file, 0x484F5553, kHouseResourceID, &houseVersion);
    GetSimulator()->SetGlobal(9, 0);
    mFamily = GetNeighborhood()->GetFamily(0);
    GetObjectModule()->KillAllObjects();
    GetFixedWorld()->Load(file, simVersion);
    GetObjectModule()->Load(file);
    GlobalDispatchInline(0x86, 0);
    GlobalDispatchInline(0x88, 0);
    GetRoomManager()->UpdateRooms();
    if (version)
        *version = simVersion;
    return 0;
}

// 0x1F5110. Wii: DoCommand. The family gets every command first. Nonzero for the commands
// handled here: 0x88 and 0x8C the lights of all rooms or one, 0x8A an object that changed (only
// a person matters), 0x8B the rooms changed, 0x8E one room's score, 0x96 a new lot size, its x
// in the high half.
int House::DoCommand(s16 command, int arg)
{
    if (mFamily)
        mFamily->MyDoCommand(command, arg);
    switch (command) {
    case 0x8b:
        GetObjectModule()->UpdateRooms(arg);
        GetRoomManager()->ComputeRooms();
        break;
    case 0x8c:
        GetRoomManager()->RoomLightingChanged(arg);
        break;
    case 0x8e:
        if (arg != 0xfffb)
            GetRoomManager()->RoomScoreChanged(arg);
        break;
    case 0x88:
        GetRoomManager()->AllRoomsLightingChanged();
        break;
    case 0x96:
        SetLotSize(arg >> 16, arg & 0xffff);
        break;
    case 0x8a: {
        cXObject *object = GetObjectModule()->GetObjectFromID(arg);
        if (object && object->GetType() == 2)
            GetNeighborhood()->UpdateInstanceVisitorTypes();
        break;
    }
    default:
        return 0;
    }
    return 1;
}

// 0x24C2B8. Wii: DoStream, the name. Versions before 0x5A had twelve more words, read and
// dropped.
void House::DoStream(ReconBuffer *buffer, int version)
{
    buffer->ReconString(mName);
    if (version < 0x5a) {
        int unused;
        for (int i = 0; i < 5; i++) {
            buffer->Recon32(&unused, 1);
            buffer->Recon32(&unused, 1);
        }
        buffer->Recon32(&unused, 1);
        buffer->Recon32(&unused, 1);
    }
}

// Wii: ComputeAndStoreLotData. What the lot is worth, for the simulator, and what it has, for the
// family.
void House::ComputeAndStoreLotData()
{
    int objects;
    int arch;
    bool hasPhone;
    bool hasBaby;
    bool hasIndoors;
    bool archOther;
    gObjectModule->ComputeStats(&objects, &arch, &hasPhone, &hasBaby, &hasIndoors);
    int value = GetFixedWorld()->ComputeArchValue(&archOther);
    if (mFamily) {
        mFamily->SetHasPhone(hasPhone);
        mFamily->SetHasBaby(hasBaby);
    }
    GetSimulator()->SetObjectsValue(objects);
    GetSimulator()->SetArchValue(value + arch);
}
