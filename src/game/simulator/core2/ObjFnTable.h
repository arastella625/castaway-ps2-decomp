#ifndef GAME_SIMULATOR_CORE2_OBJFNTABLE_H
#define GAME_SIMULATOR_CORE2_OBJFNTABLE_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ResFileData.h"

class StringBuffer;
class iResFile;

// Wii: ObjFnTable, an object type's function table: the tree ID behind each entry point and
// the check tree that guards it. PS2 vtable 0x4B89D0, which ~ObjFnTableQuickData stores last;
// the slots are the Wii's, and all but the destructor are pure. ObjSelector.h's
// ObjectFunctionTable is the stand-in its callers still see.
class ObjFnTable : public IConsoleUnknown {
public:
    // Wii: a quick-data table, ObjFnTableQuickData's constructor called out of line.
    static inline ObjFnTable *CreateInstance();

    virtual ObjectDataID GetDataID() const = 0;
    virtual int LoadFromDataID(const ObjectDataID &id) = 0;
    virtual int LoadFromIndex(u32 a, int b) = 0;
    virtual int SaveDataByID(const ObjectDataID &id) = 0;
    virtual int GetResourceName(StringBuffer &name) const = 0;
    virtual int SetResourceName(const StringBuffer &name) = 0;
    virtual int GetDataSourceType() const = 0;
    virtual int LoadOnlyNameAndIDFromIndex(u32 a, int b) = 0;
    // Inline: ObjFnTableQuickData's destructor ends with this vtable's store.
    virtual ~ObjFnTable() {}
    virtual void BuildFromOldEntries(const ObjDefinition *definition) = 0;
    virtual s16 GetTreeID(ObjEntryPoint entry) const = 0;
    virtual s16 GetCheckTreeID(ObjEntryPoint entry) = 0;
    virtual void SetTreeID(ObjEntryPoint entry, s16 id) = 0;
    virtual void SetCheckTreeID(ObjEntryPoint entry, s16 id) = 0;
    // 0 when the table loaded, else -98.
    virtual int Load(u32 file, s16 id) = 0;
};

// Wii: ObjFnTableQuickData, a function table read from a quick-data file. PS2 vtable 0x4B8418,
// which the constructor (0x1D8DB8) stores. Its interface ID is 0x4BE348E2.
class ObjFnTableQuickData : public ObjFnTable {
public:
    ObjectDataID mID;    // 0x04  Wii: GetDataID copies it out
    const ObjFnData *mData; // 0x0c  the file's entry, once loaded
    // 0x10: built by BuildFromOldEntries for an object with no table of its own; read when
    // mData is null.
    ObjFnData *mBuilt;
    int mRefCount;       // 0x14

    ObjFnTableQuickData();
    static ObjFnTable *CreateInstance(); // 0x1D8D78

    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual ObjectDataID GetDataID() const;
    virtual int LoadFromDataID(const ObjectDataID &id);
    virtual int LoadFromIndex(u32 a, int b);
    virtual int SaveDataByID(const ObjectDataID &id);
    virtual int GetResourceName(StringBuffer &name) const;
    virtual int SetResourceName(const StringBuffer &name);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 a, int b);
    virtual ~ObjFnTableQuickData();
    virtual void BuildFromOldEntries(const ObjDefinition *definition);
    virtual s16 GetTreeID(ObjEntryPoint entry) const;
    virtual s16 GetCheckTreeID(ObjEntryPoint entry);
    virtual void SetTreeID(ObjEntryPoint entry, s16 id);
    virtual void SetCheckTreeID(ObjEntryPoint entry, s16 id);
    virtual int Load(u32 file, s16 id);

    int Load(iResFile *file, s16 id); // 0x1D8F80
};

inline ObjFnTable *ObjFnTable::CreateInstance()
{
    return new ObjFnTableQuickData;
}

#endif
