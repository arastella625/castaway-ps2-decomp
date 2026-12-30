#ifndef GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H
#define GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H

#include "common/types.h"

class NghLayout;
class NghResFile;
struct MemoryDevicePort_t;

// Wii: EMC_OpStatus, how a memory card operation went; PS2 keeps it in a word. Only 1, success,
// is tested; the enumerator names are ours.
enum EMC_OpStatus { kEMC_Failed = 0, kEMC_Ok = 1 };

// Wii: NghResFileSectionHeader, what starts each cached subsection. GetSize is the Wii's: the
// words at 0xC and 4 added. Field names ours, from DecompressSection.
struct NghResFileSectionHeader {
    u32 mCompression;    // 0x00  2 thumbnails (ThumbnailCompresser), anything else LZSS
    u32 mHeaderSize;     // 0x04
    u32 mSize;           // 0x08  of the data once decompressed
    u32 mCompressedSize; // 0x0c
    u32 mChecksum;       // 0x10  of header and data, taken while this is 0
    u32 mVersion;        // 0x14  the layout's; 10 and 11 are read
    u32 mCount;          // 0x18  the resources in the section, or the thumbnail's GUID

    u32 GetSize() const { return mCompressedSize + mHeaderSize; }
};

// Wii: MemoryCardCache, a copy of the save data kept in memory (NghResFile owns one at +0x144
// and deletes it). The flags are Wii bytes
// 0x14 to 0x17 and words here, as bools are on PS2.
class MemoryCardCache {
public:
    void *mBuffer;            // 0x00  from the resource heap
    void **mSubsections;      // 0x04  DestroySubsectionCache frees each block
    u32 *mSubsectionSizes;    // 0x08  PutSection: the size of each block; name ours
    const NghLayout *mLayout; // 0x0c
    u32 mError;               // 0x10  1 not ready, 2 no memory, 3 the card; name ours
    bool field_0x14;          // 0x14  PutSection sets it: the subsections hold data
    bool mHasConfig;          // 0x18  the buffer holds the config file; name ours
    bool mInitialized;        // 0x1c  Wii: IsInitialized
    bool field_0x20;          // 0x20  Wii: SetSourceIsFile

    MemoryCardCache()
    {
        mBuffer = 0;
        mSubsections = 0;
        mSubsectionSizes = 0;
        mLayout = 0;
        mError = 0;
        field_0x14 = false;
        mHasConfig = false;
        mInitialized = false;
        field_0x20 = false;
    }

    // Wii: the destructor calls Destroy. On PS2 it is inline: NghResFile's destructor calls
    // Destroy (0x2523A8, which the names list has as the destructor), then frees the cache.
    ~MemoryCardCache() { Destroy(); }
    void DestroySubsectionCache(); // 0x252400, Wii's name
    void Destroy();
    inline void DestroyInline(); // NghResFileInline.h: SetLayout and FlushAllData inline it
    // Wii: Init, inlined on PS2 (GetMemoryCardCache). Returns 0 when there is no memory.
    inline int Init(NghLayout *layout);
    // Copies a part of the save into the block of the subsection that has this offset. A block
    // of another size is freed first.
    int PutSection(const NghLayout *layout, const char *data, u32 offset, u32 size); // 0x206EB0
    // Wii: GetSection, inlined on PS2 (NghResFile::ReadSection; body in NghResFile.cpp): copies
    // the subsection that has this offset out, 1 on success.
    inline EMC_OpStatus GetSection(const NghLayout *layout, char *buffer, u32 offset, u32 size);
    int LoadCacheFromMemoryCard(const MemoryDevicePort_t &port, NghResFile *file); // 0x207090
    int SaveAllToMemoryCard(const MemoryDevicePort_t &port);                       // 0x207400
    // Wii's name: checks a subsection that was read from the card and puts it in.
    inline int CacheNghSection(NghLayout *layout, char *data, u32 offset, u32 size, bool a);
    // Wii's names. The config file, read from the card the first time. The name list has this
    // one as PutConfig.
    int GetConfig(char *data, u32 size, const MemoryDevicePort_t &port);           // 0x207900
    inline EMC_OpStatus LoadConfigFromMemoryCard(const MemoryDevicePort_t &port);
    // The config file is 0x2000 bytes. PutConfig only copies it here.
    int PutConfig(const char *data, u32 size);                                     // 0x2524F0
    // Four bytes in one word, the first the highest.
    static int GetCurrentBuildVerNum(int a, int b, int c, int d);                  // 0x252598
    static int LoadMemoryCardToCache(const MemoryDevicePort_t &port);              // 0x2525C0
    static int SaveMemoryCardCacheToCard(const MemoryDevicePort_t &port);          // 0x252608
    static u32 GetTotalSaveGameSize();                                             // 0x252640
};

#endif