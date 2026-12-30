#ifndef ENGINE_GRAPHICS_EFONTDATA_H
#define ENGINE_GRAPHICS_EFONTDATA_H

#pragma interface

#include "base/core/EContainerStream.h"
#include "game/level/EResource.h"
#include "game/level/EStorable.h"

// Wii: EFontCharacter, streamable (an EStorable). PS2 vtable 0x500908; the type-info object 0x5B9390 is
// registered under the name "EFontCharacter" (0x3DF330), with New making 0x10 bytes.
class EFontCharacter : public EStorable {
public:
    u32 field_0x4;   // 0x04
    u32 field_0x8;   // 0x08
    u16 field_0xc;   // 0x0C
    u16 field_0xe;   // 0x0E  New allocates 0x10 bytes

    static ETypeInfo m_typeInfo; // 0x5B9390

    EFontCharacter() {}

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EFontCharacter() {}                        // 0x404C70  out of line for the vtable
    virtual void Read(EStream &stream);                 // 0x405170
    virtual void Write(EStream &stream);                // 0x4050B0
    virtual void Load(EFile &file);                     // 0x405218

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404CA0
    static void Construct(EFontCharacter *object);      // 0x404CD0
    static void Destruct(EFontCharacter *object);       // 0x404CE0
};

// Wii: EFontPage, streamable (an EStorable). PS2 vtable 0x5008B0; the type-info object 0x5B93B8 is
// registered under the name "EFontPage" (0x3DF330), with New making 0x14 bytes.
class EFontPage : public EStorable {
public:
    u32 mShaderId;      // 0x04  ERFont::LoadFont asks the shader manager for it
    EResource *mShader; // 0x08  0 until then
    u32 field_0xc;      // 0x0C
    u32 field_0x10;     // 0x10  New allocates 0x14 bytes

    static ETypeInfo m_typeInfo; // 0x5B93B8

    EFontPage();                                        // 0x4052C8

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EFontPage() {}                             // 0x404D88  out of line for the vtable
    virtual void Read(EStream &stream);                 // 0x405380
    virtual void Write(EStream &stream);                // 0x4052E8
    virtual void Load(EFile &file);                     // 0x405418
    void DeallocateShader();                            // 0x4054B0
    inline void DeallocateShaderInline();

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404DB8
    static void Construct(EFontPage *object);           // 0x404DE0
    static void Destruct(EFontPage *object);            // 0x404E00
};

// Wii: EFontSize, streamable (an EStorable). PS2 vtable 0x500858; the type-info object 0x5B9318 is
// registered under the name "EFontSize" (0x3DF330), with New making 0x2C bytes.
class EFontSize : public EStorable {
public:
    int mSize;        // 0x04  in pixels: ERFont::SetSize picks the size nearest to the one asked for
    u32 field_0x8;    // 0x08
    u32 field_0xc;    // 0x0C  1 to start with
    THashTable<u32, EFontCharacter *> mCharacters;     // 0x10
    TArray<EFontPage *, TArrayDefaultAllocator> mPages; // 0x20  New allocates 0x2C bytes

    static ETypeInfo m_typeInfo; // 0x5B9318

    EFontSize();                                        // 0x4054F0

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EFontSize();                               // 0x405548
    virtual void Read(EStream &stream);                 // 0x3F58B8
    virtual void Write(EStream &stream);                // 0x4056D8
    virtual void Load(EFile &file);                     // 0x3F59B8
    void Deallocate();                                  // 0x4055B8
    inline void DeallocateInline();
    void DeallocateShaders();                           // 0x405628
    void DeallocatePages();                             // 0x4056B8

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404EA8
    static void Construct(EFontSize *object);           // 0x404ED0
    static void Destruct(EFontSize *object);            // 0x404EF0
};

// Wii: EFontData, streamable (an EStorable). PS2 vtable 0x500800; the type-info object 0x5B9340 is
// registered under the name "EFontData" (0x3DF330), with New making 0x38 bytes.
class EFontData : public EStorable {
public:
    TNodeList<EFontSize *> mSizes; // 0x04
    int field_0x10;                // 0x10
    int field_0x14;                // 0x14  with field_0x10, what ERFont::GetLineSpacing divides by
    int field_0x18;                // 0x18
    int field_0x1c;                // 0x1C  a factor of the line spacing, when it is above 0
    int field_0x20;                // 0x20
    int field_0x24;                // 0x24
    THashTable<u32, int> field_0x28; // 0x28  New allocates 0x38 bytes

    static ETypeInfo m_typeInfo; // 0x5B9340

    EFontData();                                        // 0x405790

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EFontData();                               // 0x4057F8
    virtual void Read(EStream &stream);                 // 0x3F5C50
    virtual void Write(EStream &stream);                // 0x3F5B30
    virtual void Load(EFile &file);                     // 0x3F5DB8
    void Deallocate();                                  // 0x405868
    inline void DeallocateInline();

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404FA8
    static void Construct(EFontData *object);           // 0x404FD0
    static void Destruct(EFontData *object);            // 0x404FF0
};

// EFontData.cpp specializes these; see base/core/EContainerStream.h.
template <>
EStream &operator<<(EStream &stream, const THashTable<u32, EFontCharacter *> &table);
template <>
EStream &operator<<(EStream &stream, const THashTable<u32, int> &table);
template <>
EStream &operator>>(EStream &stream, THashTable<u32, int> &table);
template <>
EFile &operator>>(EFile &file, THashTable<u32, int> &table);
template <>
EStream &operator>>(EStream &stream, THashTable<u32, EFontCharacter *> &table);
template <>
EStream &operator>>(EStream &stream, TArray<EFontPage *, TArrayDefaultAllocator> &array);
template <>
EFile &operator>>(EFile &file, THashTable<u32, EFontCharacter *> &table);
template <>
EStream &operator<<(EStream &stream, const TNodeList<EFontSize *> &list);
template <>
EStream &operator>>(EStream &stream, TNodeList<EFontSize *> &list);
template <>
EStream &operator<<(EStream &stream, const TArray<EFontPage *, TArrayDefaultAllocator> &array);
template <>
void TArray<EFontPage *, TArrayDefaultAllocator>::SafeDeleteAll();

#endif
