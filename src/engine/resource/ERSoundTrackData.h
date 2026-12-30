#ifndef ENGINE_RESOURCE_ERSOUNDTRACKDATA_H
#define ENGINE_RESOURCE_ERSOUNDTRACKDATA_H

#pragma interface

#include "game/level/EResource.h"
#include "common/eastl.h"

// Wii: SndInstruction, four bytes of a sound track's script.
struct SndInstruction {
    u32 field_0x0;
};

// Wii: ERSoundTrackData, a resource. PS2 vtable 0x504ED0; its type-info object 0x5B95E8 is named "ERSoundTrackData" by
// the static initializer (0x3DF330 is called with the name string).
class ERSoundTrackData : public EResource {
public:
    eastl::vector<SndInstruction, eastl::allocator> mInstructions; // 0x14  New allocates 0x24 bytes

    static ETypeInfo m_typeInfo; // 0x5B95E8

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERSoundTrackData();                 // 0x455F60
    ERSoundTrackData();                                 // 0x455EF8

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x455B38
    static void Construct(ERSoundTrackData *object);    // 0x455B70
    static void Destruct(ERSoundTrackData *object);     // 0x455B90

    void Load(EFile *file);                             // 0x449A40  Wii name and signature
};

#endif
