#ifndef ENGINE_UTILITY_LZSSCOMPRESSOR_H
#define ENGINE_UTILITY_LZSSCOMPRESSOR_H

#include "common/types.h"

// Wii: LZSSCompressor, Haruhiko Okumura's public LZSS (4096-byte window, matches of 3 to 18)
// between two memory blocks.
class LZSSCompressor {
public:
    // Both return the number of bytes written, or -1 when the output block is too small.
    static int Encode(u8 *in, int inSize, u8 *out, int outSize); // 0x45D858
    static int Decode(u8 *in, int inSize, u8 *out, int outSize); // 0x45DD88
};

#endif
