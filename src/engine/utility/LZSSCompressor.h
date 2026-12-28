#ifndef ENGINE_UTILITY_LZSSCOMPRESSOR_H
#define ENGINE_UTILITY_LZSSCOMPRESSOR_H

#include "common/types.h"

// Wii: LZSSCompressor. Both return the number of bytes written.
class LZSSCompressor {
public:
    static int Decode(u8 *in, int size, u8 *out, int outSize); // 0x45DD88
};

#endif
