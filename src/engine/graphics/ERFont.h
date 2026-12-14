#ifndef ENGINE_GRAPHICS_ERFONT_H
#define ENGINE_GRAPHICS_ERFONT_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "game/level/EResource.h"

class ERC;

// Wii: the font's horizontal and vertical alignment. Values not mapped yet: GameData::
// CopyrightDraw passes 2 and 0.
enum EFontAlignX {};
enum EFontAlignY {};

// Wii: ERFont, a loaded font resource. PS2 vtable 0x505110; the type-info object is named
// "ERFont" by its static initializer. Otherwise only what GameData::CopyrightDraw uses.
class ERFont : public EResource {
public:
    u8 pad_0x14[0x4c];
    EVec4 mColor; // 0x60  Wii: SetColor, inlined on PS2
    u8 pad_0x70[0x10]; // 0x70  New allocates 0x80 bytes

    static ETypeInfo m_typeInfo; // 0x5B9520

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERFont();               // 0x453438
    virtual void Load(EFile &file);  // 0x440450

    void SetColor(const EVec4 &color) { mColor = color; }
    void SetSize(f32 width, f32 height, bool a); // 0x440560  Wii's name
    void Select(ERC *erc);                       // 0x4537F8  Wii's name
    // Wii's name and argument types; the two floats are a scale (1.0) and an alpha.
    void DrawDs(ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX,
                EFontAlignY alignY, EVec2 *size, f32 scale, f32 alpha, bool a); // 0x442670

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x453340
    void *operator new(unsigned int size, void *place); // 0x453380
    ERFont();                                           // 0x453390
    static EStorable *New();                            // 0x453238
    static void Construct(ERFont *object);              // 0x453260
    static void Destruct(ERFont *object);               // 0x453288
};

extern const EVec4 _WHITE; // 0x515230

#endif
