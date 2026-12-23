#ifndef APTCONSTANTPOOL_H
#define APTCONSTANTPOOL_H

class AptValue;

// Wii: AptConstantPool, passed and returned by value: the count and the strings of an
// ActionConstantPool. The two words are copied as one eight-byte value.
struct AptConstantPool {
    int mCount;        // 0x0
    AptValue **mItems; // 0x4
};

#endif
