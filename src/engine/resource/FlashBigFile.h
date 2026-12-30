#ifndef ENGINE_RESOURCE_FLASHBIGFILE_H
#define ENGINE_RESOURCE_FLASHBIGFILE_H

#include "common/types.h"

class EFile;
class ERTexture;

// Wii: BIG_locateentry, the BIG archive lookup: finds a file by name (or by the index in
// *index when name is 0) and returns its name, setting *index, *offset and *size. Only
// FlashBigFile calls it so far; its own module has no header yet.
const char *BIG_locateentry(const void *big, const char *name, int *index, int *offset,
                            int *size); // 0x4641F0
// Wii: BIG_count, the number of files in the archive.
int BIG_count(const void *big); // 0x45D3A8

// One loaded texture of a Flash archive: the resource and its size.
struct FlashBigTexture {
    ERTexture *mTexture; // 0x0
    int mWidth;          // 0x4
    int mHeight;         // 0x8

    FlashBigTexture(ERTexture *texture, int width, int height)
        : mTexture(texture), mWidth(width), mHeight(height)
    {
    }
    ~FlashBigTexture();
};

// Wii: FlashBigFile, a BIG archive of a Flash movie's files, loaded whole. Fields from the
// lookups: the archive, then one loaded entry per file in archive order.
class FlashBigFile {
public:
    const void *mBig; // 0x0
    void **mEntries;  // 0x4  per file: its data, or a FlashBigTexture for a texture

    FlashBigFile();                                                  // 0x453068
    ~FlashBigFile();                                                 // 0x43FF00
    void LoadFiles(EFile *file);                                     // 0x440068
    bool IsTexture(int index);                                       // 0x453078
    inline bool IsTextureInline(int index); // its body, which LoadFiles inlines
    FlashBigTexture *CreateTexture(int index);                       // 0x4402B8
    void *GetDataSection(const char *name);                          // 0x4530F0
    void *GetGeometry(const char *name);                             // 0x453138
    ERTexture *GetTexture(const char *name, int &width, int &height); // 0x453198
};

#endif
