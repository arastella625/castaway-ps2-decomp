#define CTILEPT_DECLARE_ONLY
#include "game/ERoomWall.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/utility/Fade.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/ObjectModule.h"

typedef ERoom::WallList WallList;

int log2down(int value); // 0x4637C0

// Wii: TNodeList::SafeDeleteAll. From the tail, and only when the list's flag is set.
static inline void SafeDeleteAll(WallList &list)
{
    ENodeListNode *node = list.mList.mTail;
    while (node) {
        ENodeListNode *last = node->mLast;
        ERoomWall *wall = (ERoomWall *)node->mData;
        if (list.field_0x8)
            wall->SafeDelete();
        node = last;
    }
    list.RemoveAll();
}

ERoom::ERoom()
    : mWalls8(true), mWalls4(true), mWalls2(true), mWalls1(true), mWalls10Side2(true),
      mWalls10Side4(true), mWalls20Side3(true), mWalls20Side1(true), mFences(true)
{
    mWallLists[0] = &mWalls8;
    mWallLists[1] = &mWalls4;
    mWallLists[2] = &mWalls2;
    mWallLists[3] = &mWalls1;
    mWallLists[4] = &mWalls10Side2;
    mWallLists[5] = &mWalls10Side4;
    mWallLists[6] = &mWalls20Side3;
    mWallLists[7] = &mWalls20Side1;
    mWallLists[8] = &mFences;
    field_0x0 = 0;
    mFadeFar = 300.0f;
    mFadeNear = 200.0f;
}

// 0x31D178, parked: 18 of 260 words differ, all of them which of six stack slots holds an address
// kept across the loops (the lists at 0x04, 0x10 and 0x1c, the two trees) or the delete flag.
// Tried: the tree loops written out, as a method, through a helper that takes the tree, and with
// references to the trees taken first, which is worse.
#ifdef NON_MATCHING
ERoom::~ERoom()
{
    SafeDeleteAll(mWalls8);
    SafeDeleteAll(mWalls4);
    SafeDeleteAll(mWalls2);
    SafeDeleteAll(mWalls1);
    SafeDeleteAll(mWalls10Side2);
    SafeDeleteAll(mWalls10Side4);
    SafeDeleteAll(mWalls20Side3);
    SafeDeleteAll(mWalls20Side1);
    SafeDeleteAll(mFences);
    mRoomWalls.DeleteAll();
    mOcclude.DeleteAll();
    field_0x0 = 0;
}
#endif

// Sorts the runs by room. The fences are not in it.
void ERoom::InitRoomLookupTab()
{
    mRoomWalls.DeleteAll();
    mOcclude.DeleteAll();
    for (int i = 0; i < 8; ++i) {
        if (!mWallLists[i])
            continue;
        NLIteratorPtrType *node = mWallLists[i]->Head();
        while (node) {
            ERoomWall *wall = WallList::GetValue(node);
            u16 room = wall->mRoom;
            ERedBlackTreeNode *found = mRoomWalls.Find(room, 0);
            if (found) {
                mRoomWalls.GetValue(found)->AddTail(wall);
            } else {
                WallList *list = new WallList(true);
                mRoomWalls.Insert(room, list, false);
                list->AddTail(wall);
                mOcclude.Insert(room, new ERoomOcclude, false);
            }
            node = node->mNext;
        }
    }
}

// A room's walls are opaque when every run is.
void ERoom::CalAllRoomOpaque(int context)
{
    ERedBlackTreeNode *walls = mRoomWalls.Head();
    ERedBlackTreeNode *occlude = mOcclude.Head();
    while (walls) {
        WallList *list = mRoomWalls.GetValue(walls);
        ERoomOcclude *room = mOcclude.GetValue(occlude);
        room->mWallsOpaque[context] = 1;
        NLIteratorPtrType *node = list->Head();
        while (node) {
            if (!WallList::GetValue(node)->CalWallsOpaque(context)) {
                room->mWallsOpaque[context] = 0;
                break;
            }
            node = node->mNext;
        }
        walls = walls->mNext;
        occlude = occlude->mNext;
    }
}

// A room's roof is opaque when one opaque instance of the level's list covers the box of its
// runs. The heights don't count.
void ERoom::CalRoofOpaque(int context)
{
    ERedBlackTreeNode *walls = mRoomWalls.Head();
    ERedBlackTreeNode *occlude = mOcclude.Head();
    const EVec2 &offset = _globals.mHouse->mPos;
    while (walls) {
        EBound3 box(0.0f);
        WallList *list = mRoomWalls.GetValue(walls);
        ERoomOcclude *room = mOcclude.GetValue(occlude);
        NLIteratorPtrType *node = list->Head();
        bool first = true;
        while (node) {
            ERoomWall *wall = WallList::GetValue(node);
            EVec3 start(0.0f);
            EVec3 end(0.0f);
            start.x = wall->mStart.GetYOutOfLine() + offset.y;
            start.y = wall->mStart.GetXOutOfLine() + offset.x;
            end.x = wall->mEnd.GetYOutOfLine() + offset.y;
            end.y = wall->mEnd.GetXOutOfLine() + offset.x;
            if (first) {
                box = start;
                first = false;
            } else {
                box += start;
            }
            box += end;
            node = node->mNext;
        }
        room->mRoofOpaque[context] = 0;
        ERLevel *level = _globals.mHouse->GetRLevel();
        for (int i = 0; i < level->mNumRoofs; ++i) {
            EBound3 roof(*level->mRoofs[i]->GetBounds());
            roof.mMin.z = 0.0f;
            roof.mMax.z = 0.0f;
            if (box.IsWithin(roof) && level->mRoofs[i]->mFade == 1.0f) {
                room->mRoofOpaque[context] = 1;
                break;
            }
        }
        walls = walls->mNext;
        occlude = occlude->mNext;
    }
}

// 0x31DD38
void SetAllUpOrDownForList(bool up, WallList &list)
{
    NLIteratorPtrType *node = list.Head();
    while (node) {
        ERoomWall *wall = WallList::GetValue(node);
        wall->SetWallUpDownMode(up ? 0 : 2, true);
        node = node->mNext;
    }
}

// Wii: EIWallPart::DoFadeCollisonForList.
static inline void DoFadeCollisonForList(TrapezoidFade &fade, WallList &list)
{
    NLIteratorPtrType *node = list.Head();
    while (node) {
        ERoomWall *wall = WallList::GetValue(node);
        EIWallPart::DoFadeCollisonWallList(fade, wall->mPos, wall->mParts);
        node = node->mNext;
    }
}

void ERoom::UpdateWallFade(int context)
{
    if (!_gd.mChangeHouseFlag)
        return;
    if (!_globals.mHouse)
        return;
    if (_globals.mHouse->mWallMode == 1) {
        if (!_globals.mCam)
            return;
        if (s_wallFadeParms->mEnabled) {
            DoFadeCollisonForList(g_interestFade, mWalls8);
            DoFadeCollisonForList(g_interestFade, mWalls4);
            DoFadeCollisonForList(g_interestFade, mWalls2);
            DoFadeCollisonForList(g_interestFade, mWalls1);
            DoFadeCollisonForList(g_interestFade, mWalls10Side2);
            DoFadeCollisonForList(g_interestFade, mWalls10Side4);
            DoFadeCollisonForList(g_interestFade, mWalls20Side3);
            DoFadeCollisonForList(g_interestFade, mWalls20Side1);
        }
    }
    CalAllRoomOpaque(context);
    CalRoofOpaque(context);
    CalShortDistToCam(context);
}

// SetWallState's body, which Init has inlined.
static inline void SetWallStateInline(ERoom *room, int mode)
{
    bool up = mode == 0 || mode == 1;
    SetAllUpOrDownForList(up, room->mWalls8);
    SetAllUpOrDownForList(up, room->mWalls4);
    SetAllUpOrDownForList(up, room->mWalls2);
    SetAllUpOrDownForList(up, room->mWalls1);
    SetAllUpOrDownForList(up, room->mWalls10Side2);
    SetAllUpOrDownForList(up, room->mWalls10Side4);
    SetAllUpOrDownForList(up, room->mWalls20Side3);
    SetAllUpOrDownForList(up, room->mWalls20Side1);
}

void ERoom::Init()
{
    int wallCount = 0;
    int tileCount = 0;
    ProcStandardWalls(true, wallCount, tileCount, true);
    ProcStandardWalls(false, wallCount, tileCount, true);
    ProcDiagonalWalls(wallCount, tileCount, true);
    InitRoomLookupTab();
    ERoomWall::m_wallCount = wallCount;
    ERoomWall::m_tileCount = tileCount;
    SetWallStateInline(this, _globals.mHouse->mWallMode);
}

// 0x31E240. The straight walls along one axis. Every row starts a run of its own.
void ERoom::ProcStandardWalls(bool byX, int &wallCount, int &tileCount, bool build)
{
    struct Direction {
        WallList *mList;
        int mSegment;
    };
    cFixedWorld *world = GetFixedWorld();
    int axis = byX ? 0 : 1;
    Direction directions[2][2] = {{{&mWalls1, 1}, {&mWalls4, 4}}, {{&mWalls2, 2}, {&mWalls8, 8}}};
    ERoomWallPtr wall;
    for (int i = 0; i < 2; ++i) {
        int rows = world->GetXSize();
        int columns = world->GetYSize();
        if (!byX) {
            int swap = rows;
            rows = columns;
            columns = swap;
        }
        for (int row = 0; row < rows; ++row) {
            WallList *list = directions[axis][i].mList;
            int segment = directions[axis][i].mSegment;
            int direction = log2down(segment);
            for (int column = 0; column < columns; ++column) {
                CTilePt tile(0, 0, 1);
                if (byX)
                    tile.Set(row, column, 1);
                else
                    tile.Set(column, row, 1);
                TileWalls walls = world->GetWall(tile);
                ProcessCell(*list, wall, tile, segment, 0, walls, direction, wallCount, tileCount,
                            build);
            }
            if (!build)
                wall.Delete();
            wall.SetPtr(0);
        }
    }
}

// 0x31E508. The diagonals, corner to corner both ways: those that start on one edge, then the
// other.
void ERoom::ProcDiagonalWalls(int &wallCount, int &tileCount, bool build)
{
    cFixedWorld *world = GetFixedWorld();
    int xSize = world->GetXSize();
    int ySize = world->GetYSize();
    int size = xSize > ySize ? xSize : ySize;
    ERoomWallPtr runs[2];
    for (int way = 0; way < 2; ++way) {
        for (int first = 0, edge = 0; edge < 2; ++first, ++edge) {
            for (int start = first; start < size; ++start) {
                int x, y;
                if (edge) {
                    x = 0;
                    y = start;
                } else {
                    x = start;
                    y = 0;
                }
                int column = x;
                int row = y;
                if (column >= xSize || row >= ySize)
                    break;
                for (; column < xSize && row < ySize; ++column, ++row) {
                    if (way == 0) {
                        CTilePt tile(xSize - column - 1, row, 1);
                        TileWalls walls = world->GetWall(tile);
                        ProcessCell(mWalls10Side2, runs[0], tile, 0x10, 2, walls, 4, wallCount,
                                    tileCount, build);
                        ProcessCell(mWalls10Side4, runs[1], tile, 0x10, 4, walls, 4, wallCount,
                                    tileCount, build);
                    } else {
                        CTilePt tile(column, row, 1);
                        TileWalls walls = world->GetWall(tile);
                        ProcessCell(mWalls20Side3, runs[0], tile, 0x20, 3, walls, 5, wallCount,
                                    tileCount, build);
                        ProcessCell(mWalls20Side1, runs[1], tile, 0x20, 1, walls, 5, wallCount,
                                    tileCount, build);
                    }
                }
                if (!build) {
                    runs[0].Delete();
                    runs[1].Delete();
                }
                runs[0].SetPtr(0);
                runs[1].SetPtr(0);
            }
        }
    }
}

// Wii: IsFenceStyle and IsGateStyle, functions there.
static inline bool IsFenceStyle(int style)
{
    return style == 2 || style == 0xc || style == 0xd || style == 0xe || style == 0x10;
}
static inline bool IsGateStyle(int style)
{
    return style >= 0x11 && style <= 0x15;
}

// Wii: _WallSplitTestFnTab, by direction: whether the run ends before this tile.
extern int (*_WallSplitTestFnTab[])(TileWalls &walls, CTilePt &tile); // 0x49AA58

void ERoom::ProcessCell(WallList &list, ERoomWallPtr &wall, CTilePt &tile, int segment, int side,
                        TileWalls &walls, int direction, int &wallCount, int &tileCount, bool build)
{
    int has = walls.HasWall(segment);
    bool fence = has ? IsFenceStyle(walls.GetStyle(segment)) : false;
    if (has && IsGateStyle(walls.GetStyle(segment)))
        return;
    if (has && !fence) {
        if (!wall.GetPtr()) {
            if (build) {
                wall.SetPtr(new ERoomWall(segment, side, tile, build));
                list.AddTail(wall.GetPtr());
            } else {
                wall.Delete();
                wall.SetPtr(new ERoomWall(segment, side, tile, build));
            }
            wallCount++;
            tileCount++;
        } else if (_WallSplitTestFnTab[direction](walls, tile)) {
            if (build) {
                wall.SetPtr(new ERoomWall(segment, side, tile, build));
                list.AddTail(wall.GetPtr());
            } else {
                wall.Delete();
                wall.SetPtr(new ERoomWall(segment, side, tile, build));
            }
            wallCount++;
            tileCount++;
        } else {
            if (build)
                wall.GetPtr()->AddTile(tile, walls, segment, side);
            tileCount++;
        }
    } else if (fence) {
        if (build) {
            if (segment != 1 && segment != 2) {
                int style = walls.GetStyle(segment);
                mFences.AddTail(new EFenceWall(segment, tile, style));
            }
        } else {
            wall.Delete();
        }
        wall.SetPtr(0);
    } else if (wall.GetPtr()) {
        if (!build)
            wall.Delete();
        wall.SetPtr(0);
    }
}

// The two sides of a tile that the next tile has as well. Name ours.
static inline bool IsNeighboursSegment(int segment)
{
    return segment == 2 || segment == 1;
}

int ERoom::PreviewWallBuild(bool fences)
{
    GetFixedWorld()->ComputeRooms(0);
    int rooms = 0;
    RoomManager *manager = GetRoomManager();
    {
        const RoomMap &map = manager->mRooms;
        RoomMapConstIterator it = map.begin();
        int maxId = manager->GetMaxRoomId();
        if (maxId >= 0x28)
            return 1;
        for (; it != map.end(); it++) {
            Room *room = RoomManager::GetRoom(it);
            if (room->mUsed && !room->IsOutside())
                rooms++;
        }
    }
    if (rooms >= 0x14)
        return 1;
    if (fences) {
        int count = 0;
        cFixedWorld *world = GetFixedWorld();
        int xMax = world->GetXSize() - 1;
        int yMax = world->GetYSize() - 1;
        CTilePt tile;
        TileWalls walls;
        tile.mLevel = 1;
        for (u8 x = 1; x < xMax; ++x) {
            for (u8 y = 1; y < yMax; ++y) {
                tile.mX = x;
                tile.mY = y;
                walls = world->GetWall(tile);
                for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
                    if (!IsNeighboursSegment(segment) && IsFenceStyle(walls.GetStyle(segment)))
                        count++;
                }
            }
        }
        if (count >= 200)
            return 2;
        return 0;
    }
    int wallCount = 0;
    int tileCount = 0;
    ProcStandardWalls(true, wallCount, tileCount, false);
    ProcStandardWalls(false, wallCount, tileCount, false);
    ProcDiagonalWalls(wallCount, tileCount, false);
    if (wallCount >= 500)
        return 3;
    if (tileCount >= 1000)
        return 3;
    return 0;
}

// Wii: a function that takes the direction; the first four of the lists are the straight walls.
EIWallPart *ERoom::GetWallFromTileAndSegment(int segment, CTilePt &tile) const
{
    for (int i = 0; i < 4; ++i) {
        WallList *list = mWallLists[i];
        if (list && list->Head() && WallList::GetValue(list->Head())->mSegment == segment) {
            NLIteratorPtrType *node = list->Head();
            while (node) {
                EIWallPart *part = WallList::GetValue(node)->GetWallAtTile(tile);
                if (part)
                    return part;
                node = node->mNext;
            }
            return 0;
        }
    }
    return 0;
}

// Wii: FindWallContainingSegment.
static inline ERoomWall *FindWallContainingSegment(WallList &list, int segment, CTilePt &a, CTilePt &b)
{
    NLIteratorPtrType *node = list.Head();
    while (node) {
        ERoomWall *wall = WallList::GetValue(node);
        if (wall->HasSegment(segment, a, b))
            return wall;
        node = node->mNext;
    }
    return 0;
}

void ERoom::DeleteERoomWallContainingSegment(int segment, CTilePt &a, CTilePt &b)
{
    ERoomWall *wall;
    switch (segment) {
    case 1:
        wall = FindWallContainingSegment(mWalls1, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    case 2:
        wall = FindWallContainingSegment(mWalls2, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    case 4:
        wall = FindWallContainingSegment(mWalls4, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    case 8:
        wall = FindWallContainingSegment(mWalls8, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    case 0x10:
        wall = FindWallContainingSegment(mWalls10Side4, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    case 0x20:
        wall = FindWallContainingSegment(mWalls20Side1, segment, a, b);
        if (wall)
            wall->RemoveWallsFromWorld();
        break;
    }
}

static inline int IsDoorStyle(int style)
{
    return style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17;
}
static inline int IsWindowStyle(int style)
{
    return style == 0x16;
}

// ERoomWall::DeleteWallAtTile for walls the caller has.
int ERoom::DeleteWallAtTile(const CTilePt &tile, TileWalls &walls, int segment)
{
    cFixedWorld *world = GetFixedWorld();
    CTilePt unused;
    int cost = 0;
    int style = walls.GetStyle(segment);
    if (IsDoorStyle(style) || IsWindowStyle(style)) {
        if (KillArchitecturalObject(tile, segment, cost, false))
            return cost;
    }
    if (segment == 0x10 || segment == 0x20) {
        if (world->GetFloor(tile) == 0xff)
            world->SetFloor(tile, (FloorPattern)walls.GetFloorValue(segment == 0x10 ? 4 : 3));
    }
    walls.RemoveWall(segment);
    world->SetWall(tile, walls);
    return cost;
}

// 0x31FA28. The door or window (object type 8) in that wall of the tile. Variable 13 has the sides
// it is in and variable 1 the way it faces, in eighths of a turn. The Wii has the second type
// test too.
int ERoom::KillArchitecturalObject(const CTilePt &tile, int segment, int &cost, bool kill)
{
    int found = 0;
    cost = 0;
    cXObject *object = 0;
    for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
        cXObject *candidate = *it;
        if (candidate->GetType() != 8 || candidate->GetType() == 2)
            continue;
        s16 sides = candidate->mVars[0xd];
        s16 direction = candidate->mVars[1];
        int side = TileWalls::RotateSegment(segment, ((8 - direction) & 7) / 2);
        if ((side == 1 && (sides & 8)) || (side == 8 && (sides & 4)) || (side == 2 && (sides & 1)) ||
            (side == 4 && (sides & 2))) {
            object = candidate;
            break;
        }
    }
    if (object) {
        cost = *(int *)&object->mDef[14];
        if (kill)
            GetObjectModule()->KillObject(object->mID);
        found = 1;
    }
    return found;
}

int ERoom::GetNumWalls(u16 room)
{
    int count = 0;
    ERedBlackTreeNode *found = mRoomWalls.Find(room, 0);
    if (found) {
        WallList *list = mRoomWalls.GetValue(found);
        if (list) {
            NLIteratorPtrType *node = list->Head();
            while (node) {
                count += WallList::GetValue(node)->CountWalls();
                node = node->mNext;
            }
        }
    }
    return count;
}

int ERoom::DrawWallpaperPreview(ERC *erc, u16 room, const EVec2 &pos)
{
    int count = 0;
    erc->ModelMatrixId();
    ERedBlackTreeNode *found = mRoomWalls.Find(room, 0);
    if (found) {
        WallList *list = mRoomWalls.GetValue(found);
        if (list) {
            NLIteratorPtrType *node = list->Head();
            while (node) {
                count += WallList::GetValue(node)->DrawWallpaperPreview(erc, pos);
                node = node->mNext;
            }
        }
    }
    return count;
}

WallList *ERoom::GetWallListByDirection(int direction)
{
    if (direction < 0 || direction >= 9)
        return 0;
    return mWallLists[direction];
}

int ERoom::IsRoomWallsOpaque(int room, int context)
{
    ERedBlackTreeNode *found = mOcclude.Find(room, 0);
    if (!found)
        return 0;
    ERoomOcclude *occlude = mOcclude.GetValue(found);
    if (occlude)
        return occlude->mWallsOpaque[context];
    return 0;
}

int ERoom::IsRoomRoofOpaque(int room, int context)
{
    ERedBlackTreeNode *found = mOcclude.Find(room, 0);
    if (!found)
        return 0;
    ERoomOcclude *occlude = mOcclude.GetValue(found);
    if (occlude)
        return occlude->mRoofOpaque[context];
    return 0;
}

void ERoom::SetWallState(int mode)
{
    SetWallStateInline(this, mode);
}
