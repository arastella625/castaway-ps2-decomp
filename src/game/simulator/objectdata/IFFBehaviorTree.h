#ifndef GAME_SIMULATOR_OBJECTDATA_IFFBEHAVIORTREE_H
#define GAME_SIMULATOR_OBJECTDATA_IFFBEHAVIORTREE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"

// Wii: IFFBehaviorTree, a tree loaded from an IFF file (vtable 0x4BD708). Its BHAV body is
// the base's mHeader, an array of its own. The virtual functions are in the vtable's order.
class IFFBehaviorTree : public ObjectDataBehaviorTree {
public:
    s32 field_0x60; // 0x60  the reference count

    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual int LoadFromDataID(const ObjectDataID &id);
    virtual int LoadFromIndex(u32 index, int a);
    virtual int SaveDataByID(const ObjectDataID &id);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a);
    virtual ~IFFBehaviorTree();
    virtual int GetFromDataID(const ObjectDataID &id);
};

#endif
