#ifndef GAME_SIMULATOR_UTILITY_BSTRING_H
#define GAME_SIMULATOR_UTILITY_BSTRING_H

#include "common/types.h"

// Wii: basic_string_ref, BString's counted text: the text, its length, the buffer's size, and
// the reference count at +0xC that the default constructor adds to on the shared empty block
// (0x5112C0). The same as basic_string_ref2 with 8-bit characters. Field names ours.
class basic_string_ref {
public:
    char *mText;  // 0x00
    u32 mLength;  // 0x04
    u32 mSize;    // 0x08  0 for no buffer
    u32 mRefs;    // 0x0c

    // The bodies are in BString.cpp; PS2 inlines them there.
    inline basic_string_ref(const char *text);
    inline basic_string_ref(const char *text, u32 count);
    inline basic_string_ref(const class BString &other, u32 position, u32 count);
    ~basic_string_ref(); // 0x260FC8

    inline void delete_ptr();
    // Wii's name; empty, so a range check leaves only its call to length.
    static void throwrange() {}
};

// Wii: BString, the simulator's string of 8-bit characters (BString2 holds 16-bit ones). One
// pointer to a counted block that copies share.
class BString {
public:
    basic_string_ref *mRep; // 0x00

    BString();                           // 0x261040
    BString(const char *text);           // 0x261070
    // Never called in the matched code, but its being declared keeps a BString in memory: a
    // temporary's address is then worked out at each use (cFixedWorld::UndoFloorChanges).
    BString(const BString &other);
    ~BString();                          // 0x261160
    BString &operator=(const char *text); // 0x2611E0
    BString &operator=(const BString &other); // 0x25DEF0
    bool operator==(const BString &other) const; // 0x2612C8
    const char *c_str() const;           // 0x261248
    int length() const;                  // 0x2612F0
    u32 reserve() const;                 // 0x261300  Wii's name: the buffer's size
    int compare(const BString &other, u32 position, u32 count) const; // 0x25E090  Wii's name
    // Wii's name: the text of 16-bit characters, narrowed.
    BString &assignDebug(const u16 *text); // 0x261310

    void assign_str(const char *text, u32 count); // 0x25DD70

    // Wii's names, all inlined on PS2.
    inline int compare_str(u32 position, const char *text, u32 textCount, u32 count) const;
    inline const char *data() const;
    inline char *point() const { return mRep->mText; }
    inline u32 ref_count() const { return mRep->mRefs; }
    inline void delete_ref();
};

#endif
