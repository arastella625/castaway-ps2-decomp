#ifndef COMMON_RECONBUFFER_H
#define COMMON_RECONBUFFER_H

#include "common/types.h"

namespace Memory { class HandleNode; }

// Wii: Scheme, how ReconCmprInt packs a value. Only its address is used here.
struct Scheme;
namespace Memory { class HandleNode; }

// Wii: ReconBuffer. Streams values in or out, depending on its mode. Only what the
// decompiled code uses is declared so far.
class ReconBuffer {
public:
    // Wii: ReconBuffer::Mode, as field_0xc holds it. The enumerators' names are ours.
    enum Mode { kRead, kWrite, kCount };

    ReconBuffer(); // counts; inlined on PS2 (ReconBuilder::Compact)
    ReconBuffer(void *data, int size, Mode mode, bool compressed); // 0x1DEEB0
    ~ReconBuffer();                                                // 0x1DEEE8

    u8 *mBuffer;       // 0x00  the bytes being read or written
    u32 field_0x4;     // 0x04
    int mPos;          // 0x08  the offset in mBuffer
    // 0x0c: the mode. 0 reads into the values, 1 writes them out, 2 only counts the size
    // (the uncompressed path just moves mPos on). Zero while reading.
    s32 field_0xc;     // 0x0c
    int mSwap;         // 0x10  set: each value's bytes are copied in reverse order
    u32 field_0x14;    // 0x14
    int mCompressed;   // 0x18  Wii: a byte at 0x12. Set: values go through ReconCmprInt.
    class StringSet *mStrings; // 0x1c  the destructor saves it when writing and destroys it
    u32 field_0x20;    // 0x20
    u32 field_0x24;    // 0x24  the constructor leaves it unset
    int mBitCount;     // 0x28  Wii 0x20: PadBits clears it
    int mNextMark;     // 0x2c  Wii 0x24: ReadToNextMark moves the read position here

    void EnableCompression(); // 0x1DEF68
    void Recon16(s16 *values, int count);
    void Recon32(int *values, int count);
    void ReconInt(int *values, int count); // 0x1DF0D0
    void ReconFloat(f32 *values, int count);
    void Recon8(s8 *values, int count);
    inline void Recon8Inline(s8 *values, int count); // ReconBufferInline.h
    void ReconBool(bool *value);
    void ReconString(class BString &string); // 0x1B77C8
    void ReconString(class StringBuffer &string); // 0x1B7BC8
    void ReconString(class BString2 &string); // 0x1B7938
    void ReconString(class StringBuffer2 &string); // 0x1B7D28
    void ReconCmprInt(int *value, Scheme *scheme); // 0x1B6CE8
    void ReconBits(int bits, int *value);          // 0x1B6E98  Wii's name
    void ReadToNextMark();                         // 0x1DF0F0
    void ReconMark();                              // 0x1B76C8
    // Wii: PadBits, inlined on PS2: the bits in hand are dropped.
    void PadBits() { mBitCount = 0; }
    // The PS2 build inlines this.
    bool IsReading() { return field_0xc == 0; }
    bool IsWriting() { return field_0xc == 1; } // inlined in GoalUnlock::DoStream
    bool IsCounting() { return field_0xc == 2; } // inlined in EdithVariableSet::ReconKeyBitSet
};

// Wii: Swizzle4, which reverses four bytes in place.
void Swizzle4(void *p); // 0x263FE0
// Wii: Swizzle2, which swaps two bytes in place.
void Swizzle2(void *p); // 0x264030

// Wii: ReconBuilder, whose Swizzle works on a saved record's header. Only what Swizzle touches
// is known: a byte it sets to 1 and two words it reverses.
class ReconBuilder {
public:
    static void Swizzle(void *data, int size); // 0x1DF460
    // Wii's names. Streams an object into a resource, or from one; 0 is success.
    class Memory::HandleNode *Compact(class ReconObject *object, int version); // 0x1B7F08
    int Compact(class ReconObject *object, int version, class iResFile *file, s16 id);       // 0x1DF118
    int Reconstitute(class ReconObject *object, class iResFile *file, s16 id, int *version); // 0x1DF280
    void Reconstitute(class ReconObject *object, class Memory::HandleNode *node, int *version); // 0x1DF350
};

// Wii: scheme8, scheme16 and scheme32, file statics of ReconBuffer's source. Declared extern
// here so that the rebuild links the game's copies.
extern Scheme scheme8;  // 0x510480
extern Scheme scheme16; // 0x5104A0
extern Scheme scheme32; // 0x5104C0

#endif
