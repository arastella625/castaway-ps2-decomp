#ifndef GAME_LEVEL_ESTORABLE_H
#define GAME_LEVEL_ESTORABLE_H

#include "common/types.h"

class EFile;
class EStream;

// Wii: the static type record each storable class keeps (m_typeInfo); GetTypeName, GetTypeKey
// and GetTypeVersion read its fields. The first 0xC bytes are not read yet.
struct ETypeInfo {
    u8 pad_0x0[0xC];
    const char *mName;  // 0x0C
    u32 mKey;           // 0x10
    u16 mVersion;       // 0x14
    u16 mNoName;        // 0x16  EResource::Read and Load skip the name when it is set
};

// Wii: EStorable, the base of everything the engine streams. It has no fields, so the vptr is
// at 0 on PS2 too. PS2 vtable 0x4B36E0: EResource's destructor stores it at its end.
class EStorable {
public:
    static ETypeInfo m_typeInfo; // 0x5B80F8

    virtual void SafeDelete();                           // 0x191330
    virtual const ETypeInfo *GetTypeInfo() const;        // 0x191368
    virtual const char *GetTypeName() const;             // 0x191378
    virtual u32 GetTypeKey() const;                      // 0x191388
    virtual u16 GetTypeVersion() const;                  // 0x191398
    virtual ~EStorable() {}                              // 0x1913A8  global delete
    virtual void Read(EStream &a);
    virtual void Write(EStream &a);
    virtual void Load(EFile &a);
};

#endif
