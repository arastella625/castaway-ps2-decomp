#ifndef APTMEMBERSINDEX_H
#define APTMEMBERSINDEX_H

#include "common/types.h"

extern "C" int strcmp(const char *a, const char *b);
extern "C" int memcmp(const void *a, const void *b, unsigned int size);

// The lookups gperf 2.7 wrote for the Flash names each class knows: a perfect hash of a few of
// the name's letters picks the one entry it can be. The Wii keeps hash as a function of its own;
// PS2 inlines it. The tables are statics of the functions in the original.
struct AptMemberName {
    const char *mName; // 0x0
    int mCode;         // 0x4: the case of objectMemberLookup's switch
};

// What each letter adds to the hash; the game copies the table to the stack for every call.
struct AptLetterValues {
    unsigned char mValue[256];
};

class ArrayMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x37EF98
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E10D0
    static const AptMemberName sNames[];        // 0x49E2E0
};

class TextMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x381808
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E1E50
    static const AptMemberName sNames[];        // 0x49E3F8
};

class XmlMemberIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3BAF80
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4FCDB0
    static const AptMemberName sNames[];        // 0x49F648
};

class DateMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x38D430
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E3EA0
    static const AptMemberName sNames[];        // 0x49E590
    static const s8 sLookup[];                  // 0x49E6B8: by hash, an index into sNames
};

class KeyMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x39AE98
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E8920
    static const AptMemberName sNames[];        // 0x49E840
    static const s8 sLookup[];                  // 0x49E910: by hash, an index into sNames
    static const u8 sLengths[];                 // 0x49E820
};

class MathMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x39B040
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E8B60
    static const AptMemberName sNames[];        // 0x49E948
    static const s8 sLookup[];                  // 0x49E9D8: by hash, an index into sNames
};

class LoadVarsMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x39B228
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4E8CF0
    static const AptMemberName sNames[];        // 0x49EA10
};

class SoundMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A3EF0
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4EC7C0
    static const AptMemberName sNames[];        // 0x49EB28
};

// A movie clip's member names; the codes from 200 are the clip events.
class SpriteMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A46B0
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4ED590
    static const AptMemberName sNames[];        // 0x49EB98
};

class StageMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A4830
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4EE420
    static const AptMemberName sNames[];        // 0x49F240
    static const s8 sLookup[];                  // 0x49F270: by hash, an index into sNames
    static const u8 sLengths[];                 // 0x49F238
};

class StringMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A49D8
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4EED80
    static const AptMemberName sNames[];        // 0x49F280
    static const s8 sLookup[];                  // 0x49F2E8: by hash, an index into sNames
};

class TextFormatMembersIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A7818
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4EFAB0
    static const AptMemberName sNames[];        // 0x49F330
};

class ObjectIndex {
public:
    static const AptMemberName *in_word_set(const char *text, unsigned int length); // 0x3A84E8
    static unsigned int hash(const char *text, unsigned int length);

    static const AptLetterValues sLetterValues; // 0x4F06F0
    static const AptMemberName sNames[];        // 0x49F458
    static const s8 sLookup[];                  // 0x49F580: by hash, an index into sNames
};

#endif
