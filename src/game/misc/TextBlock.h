#ifndef GAME_MISC_TEXTBLOCK_H
#define GAME_MISC_TEXTBLOCK_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"

#include "game/simulator/core2/TreeStack.h"

class ERFont;

// Wii: TextBlock, a block of text laid out with one font. No vptr, so the offsets are the
// Wii's (from TextBlock::Clear). PS2 inlines the setters; SetDirty (0x19BF00) stays a call.
class TextBlock {
public:
    int field_0x0;      // 0x00
    EVec2 mPos;         // 0x04
    EVec2 field_0xc;    // 0x0C
    EVec2 field_0x14;   // 0x14
    EVec2 mActualSize;  // 0x1C  GetActualSize returns it
    EVec4 *mColor;      // 0x24  Clear allocates it; the destructor deletes it
    f32 mShadowAlpha;   // 0x28
    f32 mShadowSize;    // 0x2C
    ERFont *mFont;      // 0x30  SetFont
    f32 mFontSize;      // 0x34  SetFontSize
    u32 mFlags;         // 0x38  1 left (SetCenterJustify clears it), 8 vertical centre,
                        //       0x10 x centred, 0x20 y centred, 0x10000000 sizes dirty
    int field_0x3c;     // 0x3C
    int field_0x40;     // 0x40
    int field_0x44;     // 0x44
    f32 mLineGap;       // 0x48  SetLineGap

    // Wii: delete through EVec4's class operator delete, which frees from the main heap.
    ~TextBlock()
    {
        if (mColor) {
            MainHeap()->Free(mColor);
        }
    }

    void SetDirty(); // 0x19BF00
    void CalcSizes(); // 0x1993E8
    void SetFont(ERFont *font)
    {
        mFont = font;
        SetDirty();
    }
    void SetXPosCentered(bool on)
    {
        if (on) {
            mFlags |= 0x10;
        } else {
            mFlags &= ~0x10;
        }
    }
    void SetYPosCentered(bool on)
    {
        if (on) {
            mFlags |= 0x20;
        } else {
            mFlags &= ~0x20;
        }
    }
    void SetCenterJustify() { mFlags &= ~1; }
    void SetVerticalCenter(bool on)
    {
        if (on) {
            mFlags |= 8;
        } else {
            mFlags &= ~8;
        }
    }
    void SetLineGap(f32 gap) { mLineGap = gap; }
    f32 GetFontSize() const { return mFontSize; }
    void SetFontSize(f32 size)
    {
        mFontSize = size;
        SetDirty();
    }
    void DrawWrappedText(class ERC *rc, EVec2 &pos, f32 y, f32 alpha); // 0x198EB8  Wii's name
    // Wii: DrawText, inlined on PS2 (TextBaseItem::Draw). The box is around the position, or
    // starts or ends there.
    void DrawText(class ERC *rc, f32 alpha)
    {
        EVec2 topLeft(mPos);
        EVec2 bottomRight(mPos);
        if (!(mFlags & 0x10))
            bottomRight.x += field_0xc.x * 0.5f;
        else
            topLeft.x -= field_0xc.x * 0.5f;
        if (!(mFlags & 0x20))
            bottomRight.y += field_0xc.y * 0.5f;
        else
            topLeft.y -= field_0xc.y * 0.5f;
        EVec2 pos(topLeft);
        if (mFlags & 1)
            ;
        else
            pos.x = bottomRight.x;
        if (mFlags & 8)
            pos.y = bottomRight.y;
        DrawWrappedText(rc, pos, topLeft.y + field_0xc.y - field_0x14.y, alpha);
    }
    EVec2 &GetActualSize()
    {
        if (mFlags & 0x10000000) {
            CalcSizes();
        }
        return mActualSize;
    }
    void SetColor(EVec4 &color) { *mColor = color; }
    void SetDropShadow(bool on)
    {
        if (on) {
            mFlags |= 0x80;
        } else {
            mFlags &= ~0x80;
        }
    }
    void Clear(); // 0x198D98

    TextBlock() : mColor(0) { Clear(); }
};
STATIC_ASSERT(TextBlock_size, sizeof(TextBlock) == 0x4C);

#endif
