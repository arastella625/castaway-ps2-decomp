#ifndef GAME_SIMULATOR_UTILITY_BSTRING_H
#define GAME_SIMULATOR_UTILITY_BSTRING_H

#include "common/types.h"

// Wii: basic_string_ref, BString's counted text: the text, its length, the buffer's size, and
// the reference count at +0xC that the default constructor adds to on the shared empty block
// (0x5112C0). The same as basic_string_ref2 with 8-bit characters. Field names ours.
class basic_string_ref {
public:
    char *mText;  // 0x00
    int mLength;  // 0x04
    int mSize;    // 0x08  0 for no buffer
    int mRefs;    // 0x0c

    ~basic_string_ref(); // 0x260FC8

    inline void delete_ptr();
};

// Wii: BString, the simulator's string of 8-bit characters (BString2 holds 16-bit ones). One
// pointer to a counted block that copies share.
class BString {
public:
    basic_string_ref *mRep; // 0x00

    BString();                           // 0x261040
    ~BString();                          // 0x261160
    BString &operator=(const char *text); // 0x2611E0
    BString &operator=(const BString &other); // 0x25DEF0
    bool operator==(const BString &other) const; // 0x2612C8
    const char *c_str() const;           // 0x261248
    int length() const;                  // 0x2612F0
    // Wii's name: the text of 16-bit characters, narrowed.
    BString &assignDebug(const u16 *text); // 0x261310

    void assign_str(const char *text, u32 count); // 0x25DD70
};

#endif
