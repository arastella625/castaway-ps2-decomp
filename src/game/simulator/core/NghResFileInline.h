#ifndef GAME_SIMULATOR_CORE_NGHRESFILEINLINE_H
#define GAME_SIMULATOR_CORE_NGHRESFILEINLINE_H

// Bodies that PS2 inlines into more than one of NghResFile's source files.

#include "base/core/engine/dependencies/EAHeap.h"
#include "game/cas/CasUtils.h" // EChecksum
#include "game/simulator/core/NghResFile.h"

EAHeap *ResourceHeap();

inline void NghResFile::DeleteList(NghResNode *node)
{
    NghResNode *cur;
    while ((cur = node) != 0) {
        node = node->mNext;
        delete cur;
    }
}

// One type's resources all go. Name ours; Wii writes it out in FlushSection.
inline void NghResFile::FlushList(u32 type)
{
    NghResNode **list = FindListByResType(type);
    DeleteList(*list);
    *list = 0;
}

inline void NghResFile::FlushCharacterDataInline(bool all)
{
    for (int i = 0; i < 2; i++) {
        if (all || i != 1) {
            DeleteList(mUserLists[i]);
            mUserLists[i] = 0;
        }
    }
    if (all) {
        for (u32 i = 0; i < (u32)s_nNumThumbnails; i++)
            mThumbnails[i] = 0;
    }
}

inline void NghResFile::FlushNeighborDataInline()
{
    for (int i = 0; i < 4; i++) {
        DeleteList(mNghLists[i]);
        mNghLists[i] = 0;
    }
}

inline EMC_OpStatus MemoryCardCache::GetSection(const NghLayout *layout, char *buffer, u32 offset, u32 size)
{
    if (!field_0x14) {
        mError = 1;
        return kEMC_Failed;
    }
    int index = layout->GetSubSectionNumberForOffset(offset);
    if (mSubsections) {
        NghResFileSectionHeader *header = (NghResFileSectionHeader *)mSubsections[index];
        if (header) {
            u32 count = size;
            if (offset != 0 && offset != layout->GetSectionOffset(1) && size > header->GetSize()) {
                count = header->GetSize();
                memset(buffer, 0, size);
            }
            memcpy(buffer, mSubsections[index], count);
            return kEMC_Ok;
        }
    }
    mError = 3;
    return kEMC_Failed;
}

inline int MemoryCardCache::Init(NghLayout *layout)
{
    if (mInitialized)
        return 1;
    field_0x14 = false;
    mHasConfig = false;
    mLayout = layout;
    DestroySubsectionCache();
    int size = layout->GetSubSectionCnt() * sizeof(void *);
    mSubsections = (void **)MainHeap()->MallocAlignedWrapper(size, 4, 0, 0);
    memset(mSubsections, 0, size);
    mSubsectionSizes = (u32 *)MainHeap()->MallocWrapper(layout->GetSubSectionCnt() * sizeof(u32), 0);
    memset(mSubsectionSizes, 0, layout->GetSubSectionCnt() * sizeof(u32));
    if (!mBuffer) {
        mBuffer = ResourceHeap()->MallocAlignedWrapper(0x2000, 0x40, 0, 0);
        if (!mBuffer) {
            mError = 2;
            return 0;
        }
    }
    mInitialized = true;
    mError = 0;
    return 1;
}

inline void MemoryCardCache::DestroyInline()
{
    DestroySubsectionCache();
    if (mBuffer) {
        ResourceHeap()->Free(mBuffer);
        mBuffer = 0;
    }
    field_0x14 = false;
    mHasConfig = false;
    mInitialized = false;
}

inline int NghResFile::WriteThumbSectionInline(void *buffer)
{
    int result = 0;
    u32 size = mLayout->GetSubSectionSize(4);
    s16 count = s_nNumThumbnails;
    for (int i = 0; i < count; i++) {
        void *at = 0;
        if (buffer)
            at = (u8 *)buffer + i * size;
        u32 a = 0;
        u32 b = 0;
        result = WriteThumbSubSection(at, i, a, b);
        if (result != 1)
            break;
    }
    return result;
}

inline void NghResFile::FlushAllHouseContentsInline()
{
    for (u32 i = 0; i < sNumHouses; i++)
        FlushHouseContents(i + 1);
}

// Wii: EMemoryCard::VerifyChecksum, a template on the header's type.
static inline int VerifyChecksum(NghResFileSectionHeader *header, u32 size)
{
    u32 checksum = header->mChecksum;
    header->mChecksum = 0;
    u32 computed = EChecksum::Compute(header, size);
    header->mChecksum = checksum;
    return checksum == computed ? 1 : -4;
}

// Wii: EMemoryCard::SetChecksum, the same.
static inline void SetChecksum(NghResFileSectionHeader *header, u32 size)
{
    header->mChecksum = 0;
    header->mChecksum = EChecksum::Compute(header, size);
}

// The first subsection and the second section have no header. field_0x20 is set for a file in
// the disc's byte order.
inline int MemoryCardCache::CacheNghSection(NghLayout *layout, char *data, u32 offset, u32 size, bool a)
{
    if (offset == 0 || offset == layout->GetSectionOffset(1))
        return PutSection(layout, data, offset,
                          layout->GetSubSectionSize(layout->GetSubSectionNumberForOffset(offset)));
    NghResFileSectionHeader *header = (NghResFileSectionHeader *)data;
    u32 total = header->GetSize();
    if (!field_0x20) {
        if (total == 0 || total > size) {
            mError = 4;
            return 0;
        }
        if (VerifyChecksum(header, total) != 1) {
            mError = 4;
            return 0;
        }
    }
    return PutSection(layout, data, offset, total);
}

#endif
