#ifndef GAME_LEVEL_ESTORABLE_H
#define GAME_LEVEL_ESTORABLE_H

#include "common/types.h"

class EFile;
class EStream;

class EStorable;

// Wii: the static type record each storable class keeps (m_typeInfo); GetTypeName, GetTypeKey
// and GetTypeVersion read its fields. Register (0x3DF330) fills it and puts it in a tree by key,
// which is how EStream::ReadStructure gets from a key in a file to a class.
struct ETypeInfo {
    EStorable *(*mNew)();        // 0x00
    void (*mConstruct)(void *);  // 0x04
    void (*mDestruct)(void *);   // 0x08
    const char *mName;           // 0x0C
    u32 mKey;                    // 0x10
    u16 mVersion;                // 0x14
    u16 mNoName;                 // 0x16  EResource::Read and Load skip the name when it is set.
                                 //       Register sets 0xFFFF, ReadStructure the file's version
    ETypeInfo *mBase;            // 0x18
    ETypeInfo *mLeft;            // 0x1C
    ETypeInfo *mRight;           // 0x20
    ETypeInfo *mNextType;        // 0x24

    ETypeInfo *Register(EStorable *(*create)(), void (*construct)(void *), void (*destruct)(void *),
                        u16 version, const char *name, ETypeInfo *base); // 0x3DF330
    void Insert();                                                       // 0x3DF3B8
    static ETypeInfo *Find(u32 key);                                     // 0x3DF440
    bool IsDerivedFrom(const ETypeInfo *type) const;                     // 0x3DF480

    static ETypeInfo *m_root;  // 0x49FD78
    static ETypeInfo *m_first; // 0x49FD7C
    static int m_count;        // 0x49FD80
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

    EStorable *CreateCopy() const;                  // 0x3D0B18  written to a stream and read back
    bool IsExactType(const ETypeInfo *type) const;  // 0x3DE010
    EStorable *DynamicCast(const ETypeInfo *type);  // 0x3DE060
};

#endif
