#ifndef GAME_APTFORMAT_H
#define GAME_APTFORMAT_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "common/types.h"

class AptWord;
class ERFont;

// Wii's name: the font the text classes measure and draw with.
extern ERFont *gpFont; // 0x49A728

// The four bytes AptFormat copies whole. Not read yet.
struct AptFormatExtra {
    u8 mBytes[4];
};

// Wii: AptFormat, how one word of a paragraph is drawn. The fields are the Wii's (from the
// constructor), its byte flags being words here; names ours but for the functions'.
class AptFormat {
public:
    bool mHasSize;          // 0x00  Wii +4: the word is measured at mSize
    bool field_0x4;         // 0x04
    bool field_0x8;         // 0x08
    bool mEndsSize;         // 0x0c  Wii +7: also measures at mSize
    int field_0x10;         // 0x10
    bool field_0x14;        // 0x14
    bool field_0x18;        // 0x18
    bool field_0x1c;        // 0x1c
    bool field_0x20;        // 0x20  1 at first; CopyForward leaves it
    f32 mSize;              // 0x24  12.0 at first
    f32 field_0x28;         // 0x28
    EVec4 *mColour;         // 0x2c  (0.4, 0.5, 0.6, 0.7) at first
    EVec4 *field_0x30;      // 0x30  the same
    f32 field_0x34;         // 0x34
    EVec2 field_0x38;       // 0x38
    EVec4 *field_0x40;      // 0x40
    AptFormatExtra *mExtra; // 0x44
    f32 mStartTime;         // 0x48  _sysclock's seconds when made
    EVec3 field_0x4c;       // 0x4c
    f32 field_0x58;         // 0x58
    EVec3 field_0x5c;       // 0x5c
    AptWord *mWord;         // 0x68
    // vptr                    0x6c

    AptFormat(AptWord *word); // 0x302BC0
    virtual ~AptFormat();     // 0x344558
    void CopyForward(AptFormat *from); // 0x303708  Wii's name
};
STATIC_ASSERT(AptFormat_size, sizeof(AptFormat) == 0x70);

#endif
