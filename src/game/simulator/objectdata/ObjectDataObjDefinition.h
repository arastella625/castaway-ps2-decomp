#ifndef GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H
#define GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4BD870.
#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/ObjDefinition.h"

class StringBuffer;

// Wii: ObjectDataObjDefinition, an object definition held as object data: a resource name, a
// resource ID and the definition, which it deletes when it owns it. Its vtable is 0x4BD870 (the
// constructor and destructor store it): IConsoleUnknown's three slots, then the Wii's eight, then
// the destructor. Its interface ID is 0x4BFB20D4.
class ObjectDataObjDefinition : public IConsoleUnknown {
public:
    eastl::basic_string<char, eastl::allocator> mName;  // 0x04  SetResourceName
    int mRefCount;                                      // 0x14  AddRef, Release
    s16 mResID;                                         // 0x18
    u8 mOwnsDefinition;                                 // 0x1a  set when given one to keep
    u8 field_0x1b;                                      // 0x1b  only the constructor clears it
    ObjDefinition *mDefinition;                         // 0x1c

    ObjectDataObjDefinition();                          // 0x25C640
    int QueryInterface(u32 id, void **out);             // 0x25CA38
    int AddRef();                                       // 0x25CAA8
    int Release();                                      // 0x25CAB8
    // A copy of the resource name; 0 when there is none.
    virtual int GetResourceName(StringBuffer *name) const; // 0x25C8E8
    virtual u32 GetResourceType() const;                // 0x25C920, 'OBJD'
    virtual int LoadFromQDataByID(u32 namespaceID, s16 id); // 0x25C930
    virtual int LoadFromIFFByID(u32 namespaceID, s16 id);   // 0x2590F8
    virtual int SaveToIFFFile(u32 namespaceID, s16 id, StringBuffer &name); // 0x2592A0
    virtual int LoadFromDBByID(u32 namespaceID, s16 id);    // 0x25CA28, 0
    virtual int SaveToDB(u32 namespaceID, s16 id, StringBuffer &name); // 0x25CA30, 0
    virtual ~ObjectDataObjDefinition();                 // 0x25C6F0

    // Wii: Reset, which the destructor calls (0x25C770) and the rest inline.
    void Reset();
    void ResetInline()
    {
        if (mOwnsDefinition) {
            delete mDefinition;
            mDefinition = 0;
            mOwnsDefinition = 0;
        }
    }
    void Detach();                            // 0x25C768, the definition is no longer owned
    void SetResourceName(StringBuffer *name); // 0x25CB00
    void SetResID(s16 id);                    // 0x25CB60
    // Borrows the definition, under the name "??????????????????".
    ObjectDataObjDefinition &operator=(const ObjDefinition &definition);
    // Keeps the definition (when it is not null), under the name "????".
    void SetOwnDefinition(ObjDefinition *definition);
};

#endif
