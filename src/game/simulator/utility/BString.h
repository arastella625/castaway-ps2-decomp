#ifndef GAME_SIMULATOR_UTILITY_BSTRING_H
#define GAME_SIMULATOR_UTILITY_BSTRING_H

#include "common/types.h"

// Wii: BString, the simulator's string of 8-bit characters (BString2 holds 16-bit ones). One
// pointer to a counted block: the text, its length, the buffer's size, and the reference count
// at +0xC that the default constructor adds to on the shared empty block (0x5112C0). Only
// declared: its functions are utility's.
class BString {
public:
    struct Rep {
        char *mText;  // 0x00
        int mLength;  // 0x04
        int mSize;    // 0x08  0 for no buffer
        int mRefs;    // 0x0c
    };
    Rep *mRep; // 0x00

    BString();                           // 0x261040
    ~BString();                          // 0x261160
    BString &operator=(const char *text); // 0x2611E0
    BString &operator=(const BString &other); // 0x25DEF0
    bool operator==(const BString &other) const; // 0x2612C8
    const char *c_str() const;           // 0x261248
    int length() const;                  // 0x2612F0
};

#endif
