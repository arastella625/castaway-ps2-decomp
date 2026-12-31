// The level's lists of instances, and its small functions. Bodies: the Wii's of the same names.
#include "game/level/ERLevel.h"
#include "base/core/EBoundTreeNode.h"
#include "base/core/FastAllocPool.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/EInstance.h"
#include "engine/graphics/ERC.h"
#include "game/EIWallPart.h"
#include "game/animation/WindTree.h"
#include "game/level/EILight.h"
#include "game/level/ELightGrid.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevelStream.h"

namespace eastl {

// EASTL 1.03's remove_copy and remove (ERLevel::RemoveInstance is their only user so far).
template <class InputIterator, class OutputIterator, class T>
inline OutputIterator remove_copy(InputIterator first, InputIterator last, OutputIterator result, const T &value)
{
    for (; first != last; ++first) {
        if (!(*first == value)) {
            *result = *first;
            ++result;
        }
    }
    return result;
}

template <class ForwardIterator, class T>
inline ForwardIterator remove(ForwardIterator first, ForwardIterator last, const T &value)
{
    first = find(first, last, value);
    if (first != last) {
        ForwardIterator i(first);
        return remove_copy(++i, last, first, value);
    }
    return first;
}

}

// Wii: the order table's entries come from this pool, and from the heap when it is empty.
extern FastAllocPool g_poolOrderTableDataObjects; // 0x50B9E8

inline EOrderTableData *AllocOTD()
{
    void *block = g_poolOrderTableDataObjects.Alloc();
    if (!block)
        block = MainHeap()->MallocWrapper(sizeof(EOrderTableData), 0);
    return (EOrderTableData *)block;
}

inline void FreeOTD(EOrderTableData *entry)
{
    if (g_poolOrderTableDataObjects.Contains(entry))
        g_poolOrderTableDataObjects.Free(entry);
    else
        MainHeap()->Free(entry);
}

inline void FreeOTDList(EOrderTableData *&list)
{
    EOrderTableData *entry = list;
    while (entry) {
        EOrderTableData *next = entry->mNext;
        FreeOTD(entry);
        entry = next;
    }
    list = 0;
}

// Wii: a member of ERLevel that doesn't use it.
inline EOrderTableData *AllocAndCopyOTD(const EOrderTableData &data)
{
    EOrderTableData *entry = AllocOTD();
    if (!entry)
        return 0;
    *entry = data;
    return entry;
}

// 0x195E00
EStream &operator<<(EStream &stream, ERLevel *level)
{
    return stream << (EStorable *)level;
}

// 0x195E20
EStream &operator>>(EStream &stream, ERLevel *&level)
{
    EStorable *object;
    stream >> object;
    level = (ERLevel *)object;
    return stream;
}

// 0x195E60
EFile &operator>>(EFile &file, ERLevel *&level)
{
    EStorable *object;
    file >> object;
    level = (ERLevel *)object;
    return file;
}

// 0x195EA0
void ERLevel::AddInstancesFromBoundTree(EStorable *object)
{
    if (object) {
        if (object->IsExactType(&EBoundTreeNode::m_typeInfo)) {
            EBoundTreeNode *node = (EBoundTreeNode *)object;
            AddInstancesFromBoundTree(node->mFirst);
            AddInstancesFromBoundTree(node->mSecond);
            node->SafeDelete();
        } else {
            EInstance *instance = (EInstance *)object;
            instance->mBoundNode = 0;
            instance->mInstanceFlags &= ~0x80;
            mInstances[mNumInstances] = instance;
            IncrementNumInstances();
        }
    }
}

// 0x195F68. The words on either side of the level are read and not used.
ERLevel *ERLevel::AllocAndLoadLevel(EFile &file)
{
    u32 before;
    EStorable *object;
    u32 after;
    file >> before;
    file >> object;
    ERLevel *level = (ERLevel *)object;
    file >> after;
    return level;
}

// 0x195FE8
void ERLevel::DestroyInstancesOriginallyReadByLevel()
{
    for (int i = mNumInstances - 1; i >= 0; --i) {
        if ((mInstances[i]->mInstanceFlags & 0x6000) == 0x2000) {
            mInstances[i]->SafeDelete();
            mInstances[i] = 0;
        }
    }
}

// 0x196080
void ERLevel::Deallocate()
{
    for (int i = mNumInstances - 1; i >= 0; --i) {
        mInstances[i]->SafeDelete();
        mInstances[i] = 0;
    }
    mNumInstances = 0;
    DeallocateMidlotInstances();
    DeallocateSub();
    mUpdateTree.RemoveAll();
    mInstancesByID.RemoveAll();
}

// 0x196148
void ERLevel::DeallocateMidlotInstances()
{
    if (mOwnsMidLotInstances) {
        for (int i = mNumMidLotInstances - 1; i >= 0; --i) {
            mMidLotInstances[i]->SafeDelete();
            mMidLotInstances[i] = 0;
        }
    }
    mNumMidLotInstances = 0;
    mMostInstances = 0;
}

// 0x1961F8
void ERLevel::InsertInstance(EInstance *instance, EInstance *parent)
{
    AddInstanceToLevel(instance);
    PrepareInstance(instance);
}

// 0x196240
void ERLevel::InsertWall(EInstance *wall, bool listed)
{
    AddInstanceToLevel(wall);
    PrepareInstance(wall);
    if (listed)
        wall->field_0x7c = (int)mWalls.AddTail((u32)wall);
    else
        wall->field_0x7c = 0;
}

// 0x1962B0
void ERLevel::RemoveWall(EInstance *wall)
{
    if (wall->field_0x7c)
        mWalls.Remove((NLIteratorPtrType *)wall->field_0x7c);
    wall->field_0x7c = 0;
    RemoveInstance(wall);
}

// 0x196308
void ERLevel::InsertLight(EILight *light)
{
    if (light->GetLightType() != 4) {
        light->field_0x7c = (int)mLights.AddTail((u32)light);
        GetLightGrid()->SetOutdated(true);
    }
}

// 0x196380
void ERLevel::RemoveLight(EILight *light)
{
    NLIteratorPtrType *position = mLights.Search((u32)light);
    if (position) {
        mLights.Remove(position);
        light->field_0x7c = 0;
    }
    GetLightGrid()->SetOutdated(true);
}

// 0x1863E0
void ERLevel::AddInstanceToLevel(EInstance *instance)
{
    instance->mLevel = this;
    AddInstanceToRoom(instance);
    if (instance->mInstanceFlags & 0x40000) {
        AddShadowCaster(instance);
    } else if (!(instance->mInstanceFlags & 0x10000)) {
        if (instance->mIsWall) {
            AddWallInstanceToLevel(instance);
        } else {
            mInstances[mNumInstances] = instance;
            IncrementNumInstances();
        }
    }
    if (instance->mInstanceFlags & 0x100) {
        u32 priority = instance->GetUpdatePriority();
        instance->mUpdateNode = mUpdateTree.Insert(priority, (u32)instance, true);
    }
}

// 0x1864E0
void ERLevel::AddInstanceToLevelHead(EInstance *instance)
{
    instance->mLevel = this;
    AddInstanceToRoom(instance);
    if (instance->mInstanceFlags & 0x40000) {
        instance->field_0x7c = (int)mShadowCasters.AddHead((u32)instance);
    } else if (!(instance->mInstanceFlags & 0x10000)) {
        for (int i = mNumInstances; i > 0; --i)
            mInstances[i] = mInstances[i - 1];
        mInstances[0] = instance;
        IncrementNumInstances();
    }
    if (instance->mInstanceFlags & 0x100) {
        u32 priority = instance->GetUpdatePriority();
        instance->mUpdateNode = mUpdateTree.Insert(priority, (u32)instance, true);
    }
}

// Wii: eastl::copy.
inline void CopyInstances(EInstance **first, EInstance **last, EInstance **result)
{
    memcpy(result, first, (char *)last - (char *)first);
}

// 0x186608: walls are kept together, those with the same wallpaper and model next to each other,
// so that Draw changes shaders less often.
void ERLevel::AddWallInstanceToLevel(EInstance *instance)
{
    EIWallPart *wall = (EIWallPart *)instance;
    if (mFirstWall == -1) {
        mFirstWall = mNumInstances;
        mLastWall = mNumInstances;
        mInstances[mNumInstances] = wall;
    } else {
        int i;
        if (wall->GetWallpaperShader()) {
            u32 shader = wall->GetWallpaperShader()->GetResId();
            for (i = mFirstWall; i <= mLastWall; ++i) {
                if (((EIWallPart *)mInstances[i])->GetWallpaperShader() &&
                    ((EIWallPart *)mInstances[i])->GetWallpaperShader()->GetResId() == shader)
                    break;
            }
            if (i < mLastWall) {
                u32 model = wall->mData.mModelID;
                int j;
                for (j = i; j <= mLastWall; ++j) {
                    // BUG: the first test looks at the same wall each time (Wii too).
                    if (((EIWallPart *)mInstances[i])->GetWallpaperShader() &&
                        ((EIWallPart *)mInstances[j])->GetWallpaperShader()->GetResId() != shader)
                        break;
                    if (((EIWallPart *)mInstances[j])->mData.mModelID == model)
                        break;
                }
                i = j;
            }
        } else {
            i = mFirstWall;
        }
        // BUG: the blocks overlap, and memcpy goes forward.
        CopyInstances(&mInstances[i], &mInstances[mNumInstances], &mInstances[i + 1]);
        mInstances[i] = wall;
        ++mLastWall;
    }
    IncrementNumInstances();
}

inline void PrepareInstanceInline(ERLevel *level, EInstance *instance)
{
    level->AddInstanceToIdMap(instance);
    instance->mLevel = level;
    instance->AddedToLevel(level);
}

// 0x1963F0
void ERLevel::PrepareInstance(EInstance *instance)
{
    PrepareInstanceInline(this, instance);
}

// 0x196440
void ERLevel::AddShadowCaster(EInstance *instance)
{
    mShadowCasters.AddTail((u32)instance);
}

inline void AddInstanceToRoomInline(ERLevel *level, EInstance *instance)
{
    int room = level->GetRoomIndex(instance);
    instance->mRoom = room;
    if (instance->mInstanceFlags & 0x10000) {
        level->mFloors[room] = instance;
        instance->field_0x7c = 0;
    } else {
        if (instance->mInstanceFlags & 0x20000)
            level->mShadowCasters.AddTail((u32)instance);
        if (instance->mInstanceFlags & 0x80000)
            level->mShadowReceivers.AddTail((u32)(EBaseInstance *)instance);
        if (instance->mInstanceFlags & 0x8000)
            instance->RegisterFloor();
    }
}

// 0x196470
void ERLevel::AddInstanceToRoom(EInstance *instance)
{
    AddInstanceToRoomInline(this, instance);
}

// 0x186828
void ERLevel::RemoveInstanceFromRoom(EInstance *instance)
{
    int room = instance->mRoom;
    if (room != -1) {
        u32 flags = instance->mInstanceFlags;
        if (flags & 0x10000) {
            mFloors[room] = 0;
        } else {
            if (flags & 0x20000) {
                NLIteratorPtrType *position = mShadowCasters.Search((u32)instance);
                if (position)
                    mShadowCasters.Remove(position);
            }
            if (flags & 0x80000) {
                NLIteratorPtrType *position = mShadowReceivers.Search((u32)(EBaseInstance *)instance);
                if (position)
                    mShadowReceivers.Remove(position);
            }
            if (flags & 0x8000)
                UnregisterFloorOTDs(instance);
        }
        instance->mRoom = -1;
    }
}

inline int GetRoomIndexInline(const ERLevel *level, EInstance *instance)
{
    s16 sub;
    s16 room;
    instance->GetLocationId(sub, room);
    if (room < 0 || room >= level->mNumRooms)
        return level->mNumRooms;
    return room;
}

// 0x196548
int ERLevel::GetRoomIndex(EInstance *instance) const
{
    s16 sub;
    s16 room;
    instance->GetLocationId(sub, room);
    if (room < 0 || room >= mNumRooms)
        return mNumRooms;
    return room;
}

// 0x1965D0
void ERLevel::NotifyInstanceMoved(EInstance *instance)
{
    int room = GetRoomIndexInline(this, instance);
    if (room != instance->mRoom && instance->mRoom != -1) {
        RemoveInstanceFromRoom(instance);
        AddInstanceToRoom(instance);
    }
}

// 0x196690
void ERLevel::AddInstanceToIdMap(EInstance *instance)
{
    if (instance->mInstanceID)
        mInstancesByID.Insert(instance->mInstanceID, (u32)instance, true);
}

// 0x1966E8
EMidLotInstance *ERLevel::FindMidLotInstance(int type)
{
    for (int i = 0; i < mNumMidLotInstances; ++i) {
        if (mMidLotInstances[i]->mObjectType == type)
            return mMidLotInstances[i];
    }
    return 0;
}

// 0x186930
void ERLevel::GetAllMidLotInstances(int type, eastl::vector<EMidLotInstance *, eastl::allocator> &instances)
{
    instances.clear();
    for (int i = 0; i < mNumMidLotInstances; ++i) {
        if (mMidLotInstances[i] && mMidLotInstances[i]->mObjectType == type)
            instances.push_back(mMidLotInstances[i]);
    }
}

inline void RemoveOwnersOTDs(EOrderTableData *&list, void *owner)
{
    EOrderTableData **link = &list;
    EOrderTableData *entry = *link;
    while (entry) {
        EOrderTableData *next = entry->mNext;
        if (entry->mOwner == owner) {
            FreeOTD(entry);
            *link = next;
        } else {
            link = &entry->mNext;
        }
        entry = next;
    }
}

// 0x196740
void ERLevel::UnregisterFloorOTDs(EInstance *instance)
{
    for (int i = 0; i < mNumRooms + 1; ++i)
        RemoveOwnersOTDs(mFloorEntries[i], instance);
}

// 0x186A60
void ERLevel::Init()
{
    SetRoomCount(0);
    for (int i = 0; i < mNumInstances; ++i) {
        PrepareInstanceInline(this, mInstances[i]);
        mInstances[i]->mInstanceFlags |= 0x2000;
        mInstances[i]->Init();
    }
    mInstancesByID.AutoSizeTable();
    field_0x2b55c = 0.0f;
    field_0x2b560 = 100.0f;
}

inline void ERLevel::RemoveInstanceFromIdMap(EInstance *instance)
{
    if (instance->mInstanceID) {
        u32 value;
        HTIteratorPtrType *position = mInstancesByID.Find(instance->mInstanceID, &value);
        while (position) {
            if ((EInstance *)value == instance) {
                mInstancesByID.Remove(position);
                break;
            }
            position = mInstancesByID.FindNext(position, &value);
        }
    }
}

// 0x186B70
void ERLevel::RemoveInstance(EInstance *instance)
{
    instance->AboutToBeRemovedFromLevel(this);
    if (instance->mUpdateNode) {
        mUpdateTree.Remove(instance->mUpdateNode);
        instance->mUpdateNode = 0;
    }
    RemoveInstanceFromRoom(instance);
    if (instance->mInstanceFlags & 0x40000) {
        NLIteratorPtrType *position = mShadowCasters.Search((u32)instance);
        if (position)
            mShadowCasters.Remove(position);
    } else if (!(instance->mInstanceFlags & 0x10000)) {
        EInstance **end = eastl::remove(&mInstances[0], &mInstances[mNumInstances], instance);
        mNumInstances -= &mInstances[mNumInstances] - end;
    }
    RemoveInstanceFromIdMap(instance);
    instance->mLevel = 0;
    instance->RemovedFromLevel(this);
}

// 0x186D88
void ERLevel::SetBounds(EInstance *instance, const EBound3 &bounds)
{
    if (bounds != *instance->GetBounds()) {
        instance->mBounds = bounds;
        // Wii too: nothing uses the answer.
        EBoundTreeNode *node = instance->mBoundNode;
        if (node)
            bounds.IsWithin(node->mBound);
    }
}

inline void AddBounds(EBound3 &sum, const EBound3 &bounds, bool &first)
{
    if (first) {
        first = false;
        sum = bounds;
    } else {
        sum += bounds;
    }
}

// 0x186F18
EBound3 ERLevel::CalcBounds()
{
    EBound3 bounds(0.0f);
    bool first = true;
    for (int i = 0; i < mNumInstances; ++i)
        AddBounds(bounds, *mInstances[i]->GetBounds(), first);
    return bounds;
}

// 0x1870E0
void ERLevel::Update()
{
    u32 priority = 0;
    ERedBlackTreeNode *node = mUpdateTree.Head();
    for (;;) {
        while (node && node->mKey == priority) {
            EInstance *instance = (EInstance *)node->mValue;
            ERedBlackTreeNode *next = node->mNext;
            if (!(instance->mInstanceFlags & 0x10))
                instance->Update();
            node = next;
        }
        if (!node)
            break;
        priority = node->mKey;
    }
    for (int i = 0; i < mNumMidLotInstances; ++i)
        mMidLotInstances[i]->Update();
    ((WallPostCollection *)mWallPosts)->Update();
    if (mNumMidLotInstances)
        TreeBranchManager::GetManager()->Update();
    for (int j = 0; j < mNumInstances; ++j)
        mInstances[j]->DoAnimation();
    TreeManager::GetManager()->Update();
    for (int k = 0; k < mNumMidLotInstances; ++k)
        mMidLotInstances[k]->DoAnimation();
    if (mNumMidLotInstances)
        TreeBranchManager::GetManager()->DoAnimation();
}

// 0x1968A0
void ERLevel::DrawOuterLotInstancesWithShadow(int first, bool all)
{
    mRC->AlphaTest(false, 5, 0.5f, 0);
    mRC->ZTest(true, 2, 1, 0);
    mRC->EnableRasterModes(0x50, 0);
    f32 height = mGroundHeight;
    height += 0.3f;
    for (int i = first; i < mNumOuterLotInstances; ++i) {
        EInstance *instance = mInstances[i];
        if (all || !(instance->field_0x4 & 1)) {
            EIStaticSubModel *subModel = instance->GetStaticSubModel();
            if (subModel)
                subModel->DrawWithShadow(*(ELevelDrawData *)mDrawData, *(EMat4 *)mShadowMatrix,
                                         (E3DWindow *)mShadowWindow, height);
        }
    }
    mRC->ZTest(true, 2, 0, 0);
}

// 0x196A80
void ERLevel::UpdateWallPosts(cXObject *object)
{
    ((WallPostCollection *)mWallPosts)->UpdateWallPosts(object);
}

// 0x189EE8
void ERLevel::RegisterFloor(EOrderTableData &data)
{
    if (mFloorEntries) {
        EOrderTableData *entry = AllocAndCopyOTD(data);
        int room = GetRoomIndexInline(this, (EInstance *)entry->mOwner);
        entry->mNext = mFloorEntries[room];
        mFloorEntries[room] = entry;
    }
}

// 0x196C18
void ERLevel::InsertInDOFForegroundObjectList(EOrderTableData &data)
{
    EOrderTableData *block = AllocOTD();
    EOrderTableData *entry = 0;
    if (block) {
        *block = data;
        entry = block;
    }
    EOrderTableData *first = mDOFForeground;
    if (!first || first->field_0x4 >= data.field_0x4) {
        entry->mNext = first;
        mDOFForeground = entry;
    } else {
        EOrderTableData *last = first;
        while (last->mNext && last->mNext->field_0x4 < data.field_0x4)
            last = last->mNext;
        entry->mNext = last->mNext;
        last->mNext = entry;
    }
}

// 0x196D80
void ERLevel::DrawOrderTableSlot(EOrderTableData *entry)
{
    while (entry) {
        EOrderTableData *next = entry->mNext;
        DrawOrderTableEntry(entry, mRC);
        entry = next;
    }
    mRC->SetAlpha(1.0f);
}

// 0x18A4E8
void ERLevel::SetRoomCount(int count)
{
    delete[] mFloors;
    mFloors = 0;
    if (mFloorEntries) {
        for (int i = 0; i < mNumRooms + 1; ++i)
            FreeOTDList(mFloorEntries[i]);
    }
    delete[] mFloorEntries;
    mFloorEntries = 0;
    mNumRooms = count;
    int size = count + 1;
    mFloors = new EInstance *[size];
    mFloorEntries = new EOrderTableData *[size];
    for (int room = 0; room < size; ++room) {
        mFloors[room] = 0;
        mFloorEntries[room] = 0;
    }
    for (int index = mNumOuterLotInstances; index < mNumInstances; ++index)
        AddInstanceToRoomInline(this, mInstances[index]);
}

// 0x196EA8
void ERLevel::UpdateLightsIntensityScale(int room, EVec3 scale)
{
    if (room >= 0 && room <= mNumRooms) {
        ELightGrid::RoomData &data = GetLightGrid()->GetRoomData(room);
        const ELightGrid::LightData *lights = GetLightGrid()->mLights;
        for (int i = data.mFirstPoint; i < data.mEndPoint; ++i) {
            EILight *light = lights[i].mLight;
            light->SetIntensityScale(scale);
            light->UseScaleIntensity(true);
        }
    }
}

// 0x196F38
void ERLevel::InitializeLightingGrid()
{
    GetLightGrid()->Flush();
}

// 0x196F58
void ERLevel::ResetLightLocations()
{
    for (NLIteratorPtrType *position = mLights.Head(); position; position = position->mNext)
        ((EILight *)position->mValue)->ResetLocation();
}

// 0x196FF0
void ERLevel::OutsideLightsInit(f32 time, Level::LightingEntry &entry)
{
    InterpolateLevelLighting(time, entry);
}

// 0x197010
void ERLevel::UpdateFloorLighting()
{
    if (mFloors) {
        for (int i = 0; i < mNumRooms; ++i) {
            if (mFloors[i])
                mFloors[i]->DoLightingCalculation();
        }
    }
}

// 0x1970A0
void ERLevel::InsertHouseObject(EOrderTableData *data)
{
    data->mNext = mHouseObjects;
    mHouseObjects = data;
}

// 0x1970C0
bool ERLevel::MidLotInitDone()
{
    return mMidLotInitDone;
}

// The four point lights that reach a place.
void ERLevel::GetLightsAtLocation(const EVec3 &pos, int room, ELights &lights)
{
    const s16 *indexes = GetLightGrid()->GetLightsAtLocationInline(pos, room);
    const ELightGrid::LightData *grid = GetLightGrid()->mLights;
    lights.mNumPoints = 0;
    for (int i = 0; i < 4; i++) {
        int index = indexes[i];
        if (index == -1)
            return;
        const ELightGrid::LightData &from = grid[index];
        ELights::Point &to = lights.mPoints[lights.mNumPoints];
        to.mLight = from.mLight;
        to.mFalloff = from.mFalloff;
        to.mPosition = from.mPos;
        to.mColor = from.mColor;
        lights.mNumPoints++;
    }
}
