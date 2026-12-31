#ifndef GAME_APTPARAGRAPH_H
#define GAME_APTPARAGRAPH_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "common/types.h"

class AptLine;

// Wii: AptParagraph, a laid out text of an APT movie. Read from its constructor and destructor
// as the UI targets inline them to measure a text; names without a Wii one are ours.
class AptParagraph {
public:
    // Wii's name; 0 is what the measuring functions pass, 2 what the two texts drawn in the
    // middle of the screen do.
    enum AptStringAlignment { kAlignment0 = 0, kAlignment2 = 2 };

    AptLine *mLines;       // 0x00  a list, which Clear deletes. Name ours.
    EVec2 field_0x4;       // 0x04  0.5, 0.5
    void *mBuffer;         // 0x0c  16 bytes, 16-aligned
    EVec2 mOrigin;         // 0x10  Build's arguments, to mAlignment. Names ours.
    EVec2 mBounds;         // 0x18
    f32 mSize;             // 0x20  the font's, which drawStringEor sets
    f32 mPrintWidth;       // 0x24
    AptStringAlignment mAlignment; // 0x28
    EVec2 field_0x2c;      // 0x2c
    u32 mCount;            // 0x34  cleared with the list
    // vptr                   0x38

    f32 GetPrintWidth() const { return mPrintWidth; }
    f32 GetParagraphHeight() const { return field_0x2c.y; }

    AptParagraph() : mLines(0)
    {
        field_0x4 = EVec2(0.5f, 0.5f);
        field_0x2c = EVec2(0.0f, 0.0f);
        mBuffer = MainHeap()->MallocAlignedWrapper(0x10, 0x10, 0, 0);
        mPrintWidth = 0.0f;
    }
    virtual ~AptParagraph(); // 0x2B9160

    // Wii's names, both functions there. The gap between two lines is a pixel.
    inline void AddLine(AptLine *line);
    f32 GetLineGap() const { return 1.0f; }

    inline void ClearInline();
    void Clear(); // 0x3448A8, Wii: Empty
    void Build(EVec2 &origin, EVec2 &bounds, f32 size, EVec4 &colour, AptStringAlignment alignment,
               u16 *text); // 0x3045D8
    // Wii's name: the number that `count` hexadecimal digits of `text` from `start` spell.
    int GetWideHexValue(const u16 *text, int start, int count) const; // 0x344910
    // Wii's name. The colours multiply the font's and are added to it.
    void Draw(class ERC *rc, struct EMat4 *matrix, const EVec4 *multiply, const EVec4 *add); // 0x3447F0
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline AptParagraph::~AptParagraph()
{
    Clear();
    void *buffer = mBuffer;
    MainHeap()->Free(buffer);
}
#endif

// The size a text takes when laid out. The same body is a member of three targets.
#define MEASURE_TEXT(text, origin, bounds, fontSize)                                           \
    AptParagraph paragraph;                                                                    \
    EVec4 colour(1.0f, 1.0f, 1.0f, 1.0f);                                                      \
    paragraph.Build(origin, bounds, fontSize, colour, AptParagraph::kAlignment0, text);        \
    EVec2 size;                                                                                \
    size.x = paragraph.GetPrintWidth();                                                        \
    size.y = paragraph.GetParagraphHeight();                                                   \
    return size;

#endif
