#ifndef ENGINE_GRAPHICS_ERFONT_H
#define ENGINE_GRAPHICS_ERFONT_H

#pragma interface

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "engine/graphics/EFontData.h"
#include "game/level/EResource.h"

class ERC;
class EWindow;
struct EMat4;

// Wii: fontFXcommand, one effect on the letters of a text; a list of them ends with a kind of 0. PS2 does not
// name the fields.
struct fontFXcommand {
    u8 mKind;  // 0x0
    u8 mValue; // 0x1  a random seed or an angle, by kind
    union {
        struct {
            u8 mAmount; // 0x2
            u8 mLetter; // 0x3  signed for the kinds that single out one letter
        };
        s16 mTurn; // 0x2
    };
};

// Wii: the font's horizontal and vertical alignment. Values not mapped yet: GameData::
// CopyrightDraw passes 2 and 0.
enum EFontAlignX {};
enum EFontAlignY {};
// Wii names, for the matrix and effects the long form of Draw takes.
enum EFontMatrixType {};

// Wii: ERFont, a loaded font resource. PS2 vtable 0x505110; the type-info object is named
// "ERFont" by its static initializer. Otherwise only what GameData::CopyrightDraw uses.
class ERFont : public EResource {
public:
    EFontData mData;   // 0x14
    f32 mHeight;       // 0x4C  the size in use, in pixels (SetSize's height, scaled)
    f32 field_0x50;    // 0x50  SetSize's width
    EFontSize *mSize;  // 0x54  the size of mData nearest to it
    u8 pad_0x58[0x8];  // 0x58
    EVec4 mColor;      // 0x60  Wii: SetColor, inlined on PS2
    int field_0x70;    // 0x70  -1 from the constructor and Select
    u8 pad_0x74[0xc];  // 0x74  New allocates 0x80 bytes

    static ETypeInfo m_typeInfo; // 0x5B9520
    static EVec2 m_vScaler;      // 0x5A82F0  Wii's name; SetSize multiplies by it

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERFont();               // 0x453438
    virtual void Load(EFile &file);  // 0x440450
    void Deallocate();               // 0x4534C8  drops the shaders, not the sizes
    inline void DeallocateInline();
    void LoadFont();                 // 0x453758
    inline void LoadFontInline();
    EVec2 DoGetStringSize(void *text, bool wide, bool normalize, EWindow *window); // 0x453510
    inline EVec2 DoGetStringSizeInline(void *text, bool wide, bool normalize, EWindow *window);
    // Wii's names for the 16-bit text; both inlined on PS2 (TextBlock::DrawWrappedText).
    EVec2 GetStringSize(const u16 *text, EWindow *window, bool normalize)
    {
        return DoGetStringSize((void *)text, true, normalize, window);
    }
    inline void Draw(ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX, EFontAlignY alignY,
                     EVec2 *size, EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a);
    f32 GetLineSpacing(EWindow *window, bool normalize); // 0x4538A0
    void DoDraw(void *text, bool wide, bool a, bool b, const EVec2 &pos, ERC *erc, EVec2 *size, EWindow *window,
                EMat4 *matrix, EVec2 *c, EFontMatrixType type, fontFXcommand *command); // 0x440810
    void DoDrawNormalize(void *text, bool wide, bool a, bool b, const EVec2 &pos, ERC *erc, EVec2 *size,
                         EWindow *window, EMat4 *matrix, EVec2 *c, EFontMatrixType type,
                         fontFXcommand *command); // 0x4414A0
    void DoDrawAlign(ERC *erc, void *text, bool wide, EVec2 pos, EFontAlignX alignX, EFontAlignY alignY,
                     EVec2 *size, EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a); // 0x442278
    // Moves a position onto the pixel grid of the window, in the directions asked for.
    void SnapPosToPixelNormalize(EVec2 &pos, bool x, bool y, EWindow *window); // 0x4421A0  Wii name and signature
    void Draw(ERC *erc, const char *text, const EVec2 &pos, EFontAlignX alignX, EFontAlignY alignY, EVec2 *size,
              EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a); // 0x4535C8

    // Turns, scales or moves the matrix of letter `index`.
    void ProcessFontFX(fontFXcommand *command, EMat4 *matrix, int index); // 0x442898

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

inline void ERFont::Draw(ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX, EFontAlignY alignY,
                         EVec2 *size, EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a)
{
    DoDrawAlign(erc, (void *)text, true, pos, alignX, alignY, size, matrix, type, command, a);
}

extern const EVec4 _WHITE; // 0x515230
// Wii's names (TextBaseItem::SetStyle).
extern const EVec4 _BLUEBLACK; // 0x515220
extern const EVec4 _YELLOW;    // 0x515250
extern const EVec4 _BLUE;      // 0x515260
extern const EVec4 _LT_GREAY;  // 0x5152C0
extern const EVec4 _DK_GREAY;  // 0x5152D0
extern const EVec4 _ORANGE;    // 0x5152E0

#endif
