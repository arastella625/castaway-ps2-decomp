#ifndef ENGINE_RESOURCE_FLASHBIGFILE_H
#define ENGINE_RESOURCE_FLASHBIGFILE_H

#include "common/types.h"

class ERTexture;

// Wii: BIG_locateentry, the BIG archive lookup: finds a file by name (or by the index in
// *index when name is 0) and returns its name, setting *index, *size and *offset. Only
// FlashBigFile calls it so far; its own module has no header yet.
const char *BIG_locateentry(const void *big, const char *name, int *index, int *size,
                            int *offset); // 0x4641F0

// One loaded texture of a Flash archive: the resource and its size.
struct FlashBigTexture {
    ERTexture *mTexture; // 0x0
    int mWidth;          // 0x4
    int mHeight;         // 0x8
};

// Wii: FlashBigFile, a BIG archive of a Flash movie's files, loaded whole. Fields from the
// lookups: the archive, then one loaded entry per file in archive order.
class FlashBigFile {
public:
    const void *mBig; // 0x0
    void **mEntries;  // 0x4  per file: its data, or a FlashBigTexture for a texture

    bool IsTexture(int index);                                       // 0x453078
    void *GetDataSection(const char *name);                          // 0x4530F0
    void *GetGeometry(const char *name);                             // 0x453138
    ERTexture *GetTexture(const char *name, int &width, int &height); // 0x453198
};

#endif
