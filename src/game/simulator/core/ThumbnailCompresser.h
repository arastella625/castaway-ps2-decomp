#ifndef GAME_SIMULATOR_CORE_THUMBNAILCOMPRESSER_H
#define GAME_SIMULATOR_CORE_THUMBNAILCOMPRESSER_H

#include "common/types.h"

// Wii: ThumbnailCompresser, for the thumbnails in a save file. A thumbnail is 0xC bytes of
// header, 0x400 pixels and a palette of 256 colours. Each colour is packed into three bytes and
// one bit that says whether it has any alpha; anything smaller than a thumbnail is copied. The
// first byte says which: 2 packed, 0 copied. Both return the number of bytes written.
class ThumbnailCompresser {
public:
    static int Encode(u8 *in, int size, u8 *out, int outSize); // 0x20EA38
    static int Decode(u8 *in, int size, u8 *out, int outSize); // 0x20EBA0
};

#endif
