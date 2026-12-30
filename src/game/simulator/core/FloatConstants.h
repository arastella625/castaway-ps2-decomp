#ifndef GAME_SIMULATOR_CORE_FLOATCONSTANTS_H
#define GAME_SIMULATOR_CORE_FLOATCONSTANTS_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/types.h"
#include "common/Vector.h"
#include "game/simulator/core/Behavior.h"

class StringBuffer;
class iResFile;
struct FloatConstantsData;

// Wii: FloatConstantItem, 8 bytes: one named number. A table is sorted by name.
struct FloatConstantItem {
    f32 mValue;        // 0x00
    const char *mName; // 0x04
};

// Wii: FloatConstants, the interface of a table of named numbers. Slots in the Wii vtable's order.
class FloatConstants : public IConsoleUnknown {
public:
    virtual ObjectDataID GetDataID() const = 0;
    virtual int LoadFromDataID(const ObjectDataID &id) = 0;
    virtual int LoadFromIndex(u32 index, int a) = 0;
    virtual int SaveDataByID(const ObjectDataID &id) = 0;
    virtual int GetResourceName(StringBuffer &name) const = 0;
    virtual int SetResourceName(const StringBuffer &name) = 0;
    virtual int GetDataSourceType() const = 0;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a) = 0;
    virtual ~FloatConstants() {}
    virtual f32 Get(const char *name, f32 missing, bool a) = 0;
    virtual bool Has(const char *name) = 0;
    virtual int Load(u32 resFile, s16 id) = 0;

    static FloatConstants *CreateInstance(); // 0x249B18
};

// Wii: FloatConstantsQuickData, a table in a loaded quick-data file (vtable 0x4BB938).
class FloatConstantsQuickData : public FloatConstants {
public:
    ObjectDataID mDataID;      // 0x04
    // The entry FindRes found; its first word is the table.
    const FloatConstantsData *mData; // 0x0c
    s32 mRefCount;             // 0x10

    FloatConstantsQuickData();
    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual ObjectDataID GetDataID() const;
    virtual int LoadFromDataID(const ObjectDataID &id);
    virtual int LoadFromIndex(u32 index, int a);
    virtual int SaveDataByID(const ObjectDataID &id);
    virtual int GetResourceName(StringBuffer &name) const;
    virtual int SetResourceName(const StringBuffer &name);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a);
    virtual ~FloatConstantsQuickData();
    virtual f32 Get(const char *name, f32 missing, bool a);
    virtual bool Has(const char *name);
    virtual int Load(u32 resFile, s16 id);

    int Load(iResFile *file, s16 id); // 0x249D48
    static const FloatConstantItem *findItem(const FloatConstantItem *begin,
                                             const FloatConstantItem *end, const char *name);

    static FloatConstants *CreateInstance(); // 0x249AF0
};

#endif
