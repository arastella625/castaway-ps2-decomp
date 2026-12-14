#ifndef ENGINE_GRAPHICS_EFONTDATA_H
#define ENGINE_GRAPHICS_EFONTDATA_H

#include "game/level/EStorable.h"

// Wii: EFontCharacter, streamable (an EStorable). PS2 vtable 0x500908; the type-info object 0x5B9390 is
// registered under the name "EFontCharacter" (0x3DF330), with New making 0x10 bytes.
class EFontCharacter : public EStorable {
public:
    u8 pad_0x4[0xc]; // 0x04  New allocates 0x10 bytes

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
    u8 pad_0x4[0x10]; // 0x04  New allocates 0x14 bytes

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

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404DB8
    static void Construct(EFontPage *object);           // 0x404DE0
    static void Destruct(EFontPage *object);            // 0x404E00
};

// Wii: EFontSize, streamable (an EStorable). PS2 vtable 0x500858; the type-info object 0x5B9318 is
// registered under the name "EFontSize" (0x3DF330), with New making 0x2C bytes.
class EFontSize : public EStorable {
public:
    u8 pad_0x4[0x28]; // 0x04  New allocates 0x2C bytes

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

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404EA8
    static void Construct(EFontSize *object);           // 0x404ED0
    static void Destruct(EFontSize *object);            // 0x404EF0
};

// Wii: EFontData, streamable (an EStorable). PS2 vtable 0x500800; the type-info object 0x5B9340 is
// registered under the name "EFontData" (0x3DF330), with New making 0x38 bytes.
class EFontData : public EStorable {
public:
    u8 pad_0x4[0x34]; // 0x04  New allocates 0x38 bytes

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

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x404FA8
    static void Construct(EFontData *object);           // 0x404FD0
    static void Destruct(EFontData *object);            // 0x404FF0
};

#endif
