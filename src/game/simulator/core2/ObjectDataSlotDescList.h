#ifndef GAME_SIMULATOR_CORE2_OBJECTDATASLOTDESCLIST_H
#define GAME_SIMULATOR_CORE2_OBJECTDATASLOTDESCLIST_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"

class SlotDescriptor;
class StringBuffer;

// Wii: ObjectDataSlotDescList, an object's slot list (SLOT) as a resource: QuickDataSlotDescList
// reads it from quick data, IFFSlotDescList from an IFF file. Its interface ID is 0x2C030753,
// which both QueryInterface bodies accept and SlotLoader::Load asks the data factory for. The
// virtual functions are in Wii vtable order after IConsoleUnknown's three; the destructor
// stores this class's vtable (0x4B8180) and nothing below it, so the base declares none.
class ObjectDataSlotDescList : public IConsoleUnknown {
public:
    u8 mResourceName[0x48]; // 0x04  a StringBuffer: GetResourceName and SetResourceName
    u32 mDataID[2];         // 0x4c  an ObjectDataID: GetDataID copies it out

    virtual void GetDataID() const;
    virtual bool LoadFromDataID(const ObjectDataID &id); // bool: Load's test is xori 1
    virtual int LoadFromIndex(u32 index, int a);
    virtual int SaveDataByID(const ObjectDataID &id);
    virtual int GetResourceName(StringBuffer &name) const;
    virtual int SetResourceName(const StringBuffer &name);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a);
    virtual ~ObjectDataSlotDescList();
    virtual int AddSlot(SlotDescriptor &slot);
    virtual int RemoveSlot(int index);
    virtual int GetNumSlots();
    virtual SlotDescriptor *GetSlot(int index);
    // A short: SlotLoader::Load keeps it in the loader when it has no ID of its own.
    virtual s16 GetStringSetID() const;
    virtual void SetStringSetID(int id);
};

#endif
