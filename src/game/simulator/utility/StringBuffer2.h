#ifndef GAME_SIMULATOR_UTILITY_STRINGBUFFER2_H
#define GAME_SIMULATOR_UTILITY_STRINGBUFFER2_H

#include "common/types.h"
#include "base/core/ewcs.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
//
// Wii: StringBuffer2, a StringBuffer of 16-bit characters. The constructor (0x2631B0, which the
// name list calls StackString2<256>'s) stores the text pointer at +0 and the capacity at +4.
class StringBuffer2 {
public:
    u16 *field_0x0; // 0x00
    int mCapacity;  // 0x04  Wii: capacity(); the text is cut to one less

    StringBuffer2(u16 *buffer, u32 capacity); // 0x2631B0
    // UIObjectBase::makeMoneyString copies the result with ewcscpy.
    const u16 *c_str() const;
    void copy(const u16 *text);              // 0x263318
    void assignDebug(const char *text);      // 0x2608F8
    void append(const u16 *text, int count); // 0x263210, -1 for the whole text
    void appendNum(int value);               // 0x263578
    int length() const;                      // 0x2631E0
    void erase();                            // 0x263200
    void copy(const StringBuffer2 &other);   // 0x2633D8
    void append(const StringBuffer2 &other, int count); // 0x263400
    u16 *AddrAt(int index);                  // 0x263518, 0 past the end
    // Wii: the first index at or after start where text begins, or -1.
    int find(const u16 *text, int start) const; // 0x263650
    // Wii: charAt, inlined into find; 0 out of range.
    u16 CharAtInline(int index) const
    {
        if (index >= 0 && index < (int)ewcslen(field_0x0))
            return field_0x0[index];
        return 0;
    }

    // As in StringBuffer: the game has erase and append both as calls and inlined.
    void EraseInline() { *field_0x0 = 0; }
    inline void AppendInline(const u16 *text, int count); // StringBuffer2.cpp
};

// Wii: StackString2<N>, a StringBuffer2 over its own array of N characters. PS2 inlines the
// constructor (UIObjectBase::makeMoneyString).
template <int N>
class StackString2 : public StringBuffer2 {
public:
    u16 mBuffer[N]; // 0x08

    StackString2() : StringBuffer2(mBuffer, N) {}
    // Wii's functions, inlined on PS2 (GetTimeString).
    StackString2(const u16 *text) : StringBuffer2(mBuffer, N) { append(text, -1); }
    StackString2 &operator=(const StackString2 &other)
    {
        copy(other);
        return *this;
    }
};

#endif
