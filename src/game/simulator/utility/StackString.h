#ifndef GAME_SIMULATOR_UTILITY_STACKSTRING_H
#define GAME_SIMULATOR_UTILITY_STACKSTRING_H

#include "common/types.h"
#include "game/simulator/utility/StringBuffer.h"

// Wii: StackString<N>, a StringBuffer over its own N-byte array. The buffer constructor
// (0x262B80) stores the text pointer at +0 and the capacity at +4. 0x48 bytes for N = 64, the size of
// the resource names in the slot lists and behaviour trees. PS2 inlines the constructor
// (iResFile::AddWithLanguage).
template <int N>
class StackString : public StringBuffer {
public:
    char mBuffer[N]; // 0x08

    StackString() : StringBuffer(mBuffer, N) {}
    // Wii: StackString(const char *), the buffer constructor then append (inlined on PS2).
    StackString(const char *text) : StringBuffer(mBuffer, N) { append(text, -1); }
    // Wii: StackString(const StringBuffer &) and the copy constructor, the same way. The
    // compiler's own copy would point into the other one's array.
    StackString(const StringBuffer &text) : StringBuffer(mBuffer, N) { append(text, -1); }
    StackString &operator=(const StackString &text)
    {
        copy(text);
        return *this;
    }
    StackString(const StackString &text) : StringBuffer(mBuffer, N) { append(text, -1); }
};

#endif
