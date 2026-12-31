#ifndef GAME_APTWORD_H
#define GAME_APTWORD_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "common/types.h"
#include "engine/graphics/ERFont.h"
#include "game/AptFormat.h"

class AptLine;
class ERC;
struct EMat4;

// Wii: AptWord, one word of a laid out paragraph. PS2 vtable 0x4DB118. The fields are the
// Wii's; names ours but for the functions'.
class AptWord {
public:
    AptWord *mNext;          // 0x00  Wii +4
    AptLine *mLine;          // 0x04  AddWord sets it
    u16 *mText;              // 0x08  its own copy, on the main heap
    AptFormat *mFormat;      // 0x0c  how it is drawn, from its first letter
    AptFormat *mAfterFormat; // 0x10  what follows it
    int mLineFeeds;          // 0x14
    int mSpaces;             // 0x18
    EVec2 mPos;              // 0x1c
    EVec2 mStringSize;       // 0x24
    // vptr                     0x2c

    AptWord() : mNext(0), mText(0), mFormat(0), mAfterFormat(0), mLineFeeds(0), mSpaces(0)
    {
        mPos = EVec2(0.5f, 0.5f);
        mStringSize = EVec2(0.0f, 0.0f);
    }
    virtual ~AptWord(); // 0x343A20
    virtual void Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add); // 0x303890
    virtual void InsertSpace();    // 0x303F20
    virtual void Resize(f32 size); // 0x344608

    // Wii: SetWord, a function there: a copy of `length` characters, measured.
    void SetWord(const u16 *text, int length, EVec2 &pos)
    {
        mPos = pos;
        u16 *old = mText;
        u16 *copy = (u16 *)MainHeap()->MallocWrapper((length + 1) * sizeof(u16), 0);
        ewcsncpy(copy, text, length);
        copy[length] = 0;
        mText = copy;
        mStringSize = gpFont->DoGetStringSize(mText, true, false, 0);
        if (old)
            MainHeap()->Free(old);
    }
    // Wii's names, these three, functions there.
    void AddLineFeed() { mLineFeeds++; }
    void AddSpace() { mSpaces++; }
    // The word gets formats of its own if it has none, then the other word's.
    void ForceFormat(const AptWord *from)
    {
        if (!mFormat) {
            mFormat = new AptFormat(this);
            mAfterFormat = new AptFormat(this);
        }
        if (from) {
            if (from->mFormat)
                mFormat->CopyForward(from->mFormat);
            if (from->mAfterFormat)
                mAfterFormat->CopyForward(from->mAfterFormat);
        }
    }
    void SetFontSize() const
    {
        if (mFormat && (mFormat->mHasSize || mFormat->mEndsSize))
            gpFont->SetSize(mFormat->mSize, 1.0f, true);
    }
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline AptWord::~AptWord()
{
    if (mText)
        MainHeap()->Free(mText);
    if (mFormat) {
        delete mFormat;
        if (mAfterFormat) {
            delete mAfterFormat;
            mAfterFormat = 0;
        }
    }
}
#endif
STATIC_ASSERT(AptWord_size, sizeof(AptWord) == 0x30);

#endif
