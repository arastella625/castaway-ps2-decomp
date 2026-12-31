#include "game/EIFloor.h"
#include "base/core/FastAllocPool.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/ERoom.h"
#include "game/EFloorShdTblNode.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EShaderManager.h"
#include "game/EHouse.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EResource.h"

const char *EIFloor::GetInstName(EInstance::InstType &type)
{
    type = EInstance::INST_TYPE_FLOOR;
    return "I'm an EIFloor obj";
}

void EIFloor::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIFloor::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIFloor::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIFloor::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIFloor::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIFloor::~EIFloor()
{
    Cleanup();
}

void EIFloor::Update()
{
}

int EIFloor::GetNumRoomID()
{
    return mNumRooms;
}

// Marks the floor's pixels in the stencil with `value`.
void EIFloor::DrawStencil(ELevelDrawData &data, int value)
{
    data.DirtyModelMatrix();
    ERC *erc = data.mRC;
    erc->ModelMatrixId();
    erc->Texture(0, 0);
    erc->Stencil(2, 0, value);
    EFloorTileGroup *group = mGroups;
    while (group) {
        erc->DisplayList(group->mDL);
        group = group->mNext;
    }
    erc->Stencil(0, 0, 0);
    data.DirtyShader();
}

void EIFloor::DrawShadow(ELevelDrawData &data)
{
    EFloorTileGroup *group = mGroups;
    ERC *erc = data.mRC;
    while (group) {
        erc->DisplayList(group->mDL);
        group = group->mNext;
    }
}

int EIFloor::VisibilityTest(E3DWindow &window)
{
    return window.Test(mFloorBounds);
}

void EIFloor::Cleanup()
{
    if (GetLevel())
        GetLevel()->RemoveInstance(this);
    EFloorTileGroup *group = mGroups;
    while (group) {
        EFloorTileGroup *next = group->mNext;
        delete group;
        group = next;
    }
    mGroups = 0;
    field_0x10c = 0;
    field_0x110 = 0;
}

EFloorTileGroup::~EFloorTileGroup()
{
    _pGfx->Destroy(mDL);
    mShader->DelRef();
}

// The first of the level's four shaders (g_levelShaders), held once more for the ceilings.
void EIFloor::LoadCeilingShader()
{
    if (!m_sCeilingShader)
        m_sCeilingShader = (ERShader *)_shaderman.AddRef(0xCA32F60F, 0, 0);
}

void EIFloor::UnloadCeilingShader()
{
    RESOURCE_DELREF(m_sCeilingShader);
}

// 0x32E910: 2 of 140 words differ. The load of the iterator's first object goes to $v1, the
// game's to $v0. Tried: for and while loops, one exit and three, int and bool results, the choice
// as an if and as ?:, and the object named outside the loop.
#ifdef NON_MATCHING
#define CTILEPT_DECLARE_ONLY
#include "game/EFloorShdTblNode.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectIterator.h"

// Whether an object on the tile takes the place of its floor.
inline int EFloorShdTblNode::CheckForObjectsInFloor(const CTilePt &tile)
{
    ObjectIterator it(tile, ObjectIterator::kAll);
    for (; !it.finished(); ++it) {
        cXObject *object = *it;
        if (object->mDef[0x5b] & 6)
            return true;
        if (object->GetData(8) & 0x2000)
            return true;
    }
    return false;
}

// Whether the lot's floors fit: fewer than 400 strips.
int EFloorShdTblNode::PreviewTable()
{
    EFloorStripInfo info;
    int count = 0;
    int rows = GetFixedWorld()->GetXSize() - 1;
    int cols = GetFixedWorld()->GetYSize() - 1;
    for (int row = 1; row < rows; row++) {
        info.SetRow(row);
        u8 lastFloor = 0xff;
        info.SetCol0(0);
        info.SetCol1(0);
        CTilePt start(row, 0, 1);
        u16 lastRoom = GetFixedWorld()->GetRoom(start);
        for (u8 col = 1; col < cols; col++) {
            CTilePt tile(row, col, 1);
            FloorPattern pattern = GetFixedWorld()->GetFloor(tile);
            u8 floor = CheckForObjectsInFloor(tile) ? 0xff : (u8)pattern;
            u16 room = GetFixedWorld()->GetRoom(tile);
            if (floor != lastFloor || room != lastRoom) {
                if (lastFloor != 0xff)
                    count++;
                lastRoom = room;
                info.SetCol0(col);
                info.SetCol1(col);
                lastFloor = floor;
            } else {
                info.SetCol1(col);
            }
        }
        if (lastFloor != 0xff)
            count++;
    }
    return count < 400;
}
#endif

bool EIFloor::TestCreateFloors()
{
    return EFloorShdTblNode::PreviewTable() != 0;
}

// Wii's names: where the floor instances come from, and the block it carves up.
extern FastAllocPool *g_eIFloorAllocPool; // 0x49AD84
extern void *g_pFloorAllocPoolBuffer;     // 0x49AD88

void EIFloor::operator delete(void *block)
{
    if (g_eIFloorAllocPool) {
        if (block)
            m_nAlloced--;
        g_eIFloorAllocPool->Free(block);
    }
}

extern TRoomTree<EIFloor *> g_floors; // 0x515320  Wii: EIFloor::m_floors

void EIFloor::DestroyFloors()
{
    g_floors.SafeDeleteAll();
    if (g_eIFloorAllocPool)
        delete g_eIFloorAllocPool;
    g_eIFloorAllocPool = 0;
    MainHeap()->Free(g_pFloorAllocPoolBuffer);
    g_pFloorAllocPoolBuffer = 0;
}

// Wii: a call to EFloorShdTblNode::EmptyTable, inlined here: every floor's shader and strips
// go, then the ceilings' lists.
void EIFloor::CreateFloors(EHouse *)
{
    EFloorShdTblNode::EmptyTable();
}
