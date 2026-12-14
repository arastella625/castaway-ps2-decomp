#ifndef GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H
#define GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/cXMTObject.h"

class StringBuffer;

// Wii: ObjectDataObjDefinition, an object definition held as object data: a resource name, a
// resource ID and the definition, which it deletes when it owns it. Only the fields these
// functions touch are known; the first word is not (the Wii class has a vtable, not laid out
// here yet).
class ObjectDataObjDefinition {
public:
    u32 field_0x0;                                      // 0x00
    eastl::basic_string<char, eastl::allocator> mName;  // 0x04  SetResourceName
    u32 field_0x14;                                     // 0x14
    s16 mResID;                                         // 0x18
    u8 mOwnsDefinition;                                 // 0x1a  set when given one to keep
    ObjDefinition *mDefinition;                         // 0x1c

    // Wii: Reset, inlined on PS2. Deletes an owned definition.
    void Reset()
    {
        if (mOwnsDefinition) {
            delete mDefinition;
            mDefinition = 0;
            mOwnsDefinition = 0;
        }
    }
    void SetResourceName(StringBuffer *name); // 0x25CB00
    void SetResID(s16 id);                    // 0x25CB60
    // Borrows the definition, under the name "??????????????????".
    ObjectDataObjDefinition &operator=(const ObjDefinition &definition);
    // Keeps the definition (when it is not null), under the name "????".
    void SetOwnDefinition(ObjDefinition *definition);
    // Wii: the definition with this ID from the namespace's quick-data file, borrowed as
    // operator= does (inlined here). Always 1.
    int LoadFromQDataByID(u32 namespaceID, s16 id);
};

#endif
