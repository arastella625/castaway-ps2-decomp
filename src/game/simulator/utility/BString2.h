#ifndef GAME_SIMULATOR_UTILITY_BSTRING2_H
#define GAME_SIMULATOR_UTILITY_BSTRING2_H

#include "common/types.h"

class basic_string_ref2;

// Wii: BString2, the simulator's string of 16-bit characters: one pointer to a counted text,
// which copies share until one of them changes. BString holds 8-bit ones.
class BString2 {
public:
    basic_string_ref2 *mRef; // 0x00

    BString2();                                                  // 0x261588
    BString2(const u16 *text);                                   // 0x25EA20
    BString2(const u16 *text, u32 count);                        // 0x2615B8
    BString2(const u16 *text, u32 count, u32 spare);             // inlined in operator+
    // The copy constructor too: operator+ passes the defaults.
    BString2(const BString2 &other, u32 position = 0, u32 count = 0xFFFFFFFFUL); // 0x25E8B0
    ~BString2();                                                 // 0x261698
    static BString2 s_empty; // 0x5112D0  Wii's name

    BString2 &operator=(const BString2 &other);                  // 0x25EB10
    BString2 &operator=(const u16 *text);                        // 0x261738
    BString2 &operator+=(const BString2 &other);                 // 0x261790
    BString2 &operator+=(const u16 *text);                       // 0x2617F8
    BString2 &append(const BString2 &other, u32 position, u32 count); // 0x261850
    BString2 &append(const u16 *text);                           // 0x2618F8
    BString2 &assign(const BString2 &other, u32 position, u32 count); // 0x261950
    BString2 &assign(const u16 *text);                           // 0x261A70
    BString2 &replace(u32 position, u32 count, const BString2 &other, u32 otherPosition,
                      u32 otherCount);                           // 0x261AC8
    BString2 &replace(u32 position, u32 count, const u16 *text); // 0x261BB8
    BString2 &replace(u32 position, u32 count, u16 c, u32 repeat); // 0x25EF10
    BString2 &erase(u32 position, u32 count);                    // 0x25EC88
    u16 get_at(u32 position) const;                              // 0x2613E8
    u16 operator[](u32 position) const;                          // 0x261440
    u16 &operator[](u32 position);                               // 0x25F378
    const u16 *c_str() const;                                    // 0x261C50
    int length() const;                                          // 0x261F98
    u32 reserve() const;                                         // 0x261FA8
    u32 find(u16 c, u32 position) const;                         // 0x261CA8
    u32 find(const BString2 &other, u32 position) const;         // 0x25F4F0
    BString2 substr(u32 position, u32 count) const;              // 0x25F680
    // 0 when equal, from the position on.
    int compare(const BString2 &other, u32 position, u32 count) const; // 0x261DA0
    int compare(const u16 *text, u32 position) const;            // 0x261EB8
    // Wii's name: the text of 8-bit characters, widened.
    BString2 &assignDebug(const char *text); // 0x261FB8

    void assign_str(const u16 *text, u32 count); // 0x25E1A0
    void append_str(const u16 *text, u32 count); // 0x25E320
    void replace_str(u32 count, u32 position, const u16 *text, u32 textCount); // 0x25E520

public:
    inline const u16 *data() const;
    inline u16 *point() const;
    inline u32 ref_count() const;
    inline void delete_ref();
    inline void unique();
    inline int compare_str(u32 position, const u16 *text, u32 textCount, u32 count) const;
    inline u32 find_str(u32 position, const u16 *text, u32 count) const;

    // Strings are allocated from the main heap and freed to it.
    static void *operator new(unsigned int size);
    static void operator delete(void *string);
};

BString2 operator+(const BString2 &string, u16 c); // 0x25F7D8
bool operator==(const BString2 &a, const BString2 &b); // 0x25F9A0

bool operator!=(const BString2 &a, const BString2 &b); // 0x25FA98

#endif
