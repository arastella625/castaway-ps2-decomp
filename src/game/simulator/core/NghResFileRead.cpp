#include "game/simulator/core/NghResFile.h"

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EGlobal.h"
#include "engine/utility/LZSSCompressor.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFileInline.h"
#include "game/simulator/core/ThumbnailCompresser.h"

// Whether a section's lists hold anything. The host case walks the houses for a check that is
// compiled out: its loops are still there and do nothing.
inline bool NghResFile::IsSectionLoaded(u32 section) const
{
    bool loaded = false;
    u32 i;
    switch (section) {
    case 0:
        if (mNghLists[2] == 0) {
            for (i = 0; i < sNumHouses; i++) {
            }
            loaded = false;
        } else {
            for (i = 0; i < sNumHouses; i++) {
            }
            loaded = true;
        }
        break;
    case 1:
        if (mNghLists[0] == 0)
            loaded = false;
        else
            loaded = true;
        break;
    case 2:
        loaded = mUserLists[1] != 0;
        break;
    case 3:
        loaded = AreHouseContentsLoaded(GetCurrentHouse());
        break;
    }
    return loaded;
}

// Wii: FlushSection. A section's lists are emptied if they hold anything: the host section's are
// a neighbourhood list and two of every house's, the current house staying what it was.
void NghResFile::FlushSection(u32 section)
{
    if (!IsSectionLoaded(section))
        return;
    u32 house = GetCurrentHouse();
    u32 i;
    switch (section) {
    case 0: {
        FlushList('TATT');
        for (i = 0; i < sNumHouses; i++) {
            SetCurrentHouseInline(i + 1);
            FlushList('SIMI');
            FlushList('HOUS');
        }
        SetCurrentHouseInline(house);
        break;
    }
    case 1:
        FlushList('NGBH');
        FlushList('NBRS');
        FlushList('FAMI');
        FlushList('User');
        break;
    case 2: {
        FlushList('thmb');
        for (i = 0; i < (u32)s_nNumThumbnails; i++)
            mThumbnails[i] = 0;
        break;
    }
    case 3:
        FlushHouseContents(house);
        break;
    }
}

NghResFileSectionHeader *NghResFile::DecompressSection(NghResFileSectionHeader *section, bool)
{
    u32 headerSize = section->mHeaderSize;
    u32 compressedSize = section->mCompressedSize;
    if (VerifyChecksum(section, compressedSize + headerSize) != 1)
        return 0;
    NghResFileSectionHeader *result = (NghResFileSectionHeader *)MainHeap()->MallocAlignedWrapper(
        section->mHeaderSize + section->mSize, 0x40, 0, 0);
    memcpy(result, section, section->mHeaderSize);
    switch (section->mVersion) {
    case 10:
    case 11:
        if (section->mCompression == 2) {
            u32 size = ThumbnailCompresser::Decode((u8 *)section + section->mHeaderSize, section->mCompressedSize,
                                                   (u8 *)result + section->mHeaderSize, section->mSize);
            if (size != section->mSize) {
                MainHeap()->Free(result);
                return 0;
            }
        } else {
            u32 size = LZSSCompressor::Decode((u8 *)section + section->mHeaderSize, section->mCompressedSize,
                                              (u8 *)result + section->mHeaderSize, section->mSize);
            if (size != section->mSize) {
                MainHeap()->Free(result);
                return 0;
            }
        }
        break;
    default:
        return 0;
    }
    return result;
}

int NghResFile::ReadHostSection(void *buffer, bool a)
{
    if (IsSectionLoaded(0))
        return 1;
    EMC_OpStatus status = kEMC_Ok;
    void *data = buffer;
    if (!data)
        data = ReadSection(mLayout->GetSectionOffset(2), mLayout->GetSectionTotalSize(2), a, status);
    if (status == kEMC_Ok) {
        NghResFileSectionHeader *section = DecompressSection((NghResFileSectionHeader *)data, a);
        u32 count = section->mCount;
        void *tables = (u8 *)section + section->mHeaderSize;
        u32 *types = GetTableResArray(tables);
        u32 *offsets = GetStartOffsetArray(tables, count);
        u32 *lengths = GetChunkLengthArray(tables, count);
        u16 *ids = GetResIndexArray(tables, count);
        StackString<64> name;
        for (u32 i = 0; i < 1; i++) {
            u32 type = *types++;
            u32 offset = *offsets++;
            u32 length = *lengths++;
            u16 id = *ids++;
            Memory::HandleNode *node = Memory::HAlloc(length);
            memcpy(Memory::HLock(node), (u8 *)section + offset, length);
            Add(node, type, id, name, true);
        }
        u16 firstID = 0;
        u32 firstLength = 0;
        u32 secondType = 0;
        u16 secondID = 0;
        u32 firstType = 0;
        u32 secondLength = 0;
        u32 lastOffset = 0;
        u32 current = GetCurrentHouse();
        for (u32 house = 0; house < sNumHouses; house++) {
            SetCurrentHouseInline(house + 1);
            for (u32 i = 0; i < 2; i++) {
                u32 type = *types++;
                u32 offset = *offsets++;
                u32 length = *lengths++;
                u16 id = *ids++;
                if (field_0x154) {
                    if (house == 26) {
                        if (i == 0) {
                            firstType = type;
                            firstID = id;
                            firstLength = length;
                        } else if (i == 1) {
                            secondType = type;
                            secondID = id;
                            secondLength = length;
                        }
                        lastOffset = offset;
                    } else if (house >= 27) {
                        if (i == 0) {
                            type = firstType;
                            id = firstID;
                            length = firstLength;
                        } else if (i == 1) {
                            type = secondType;
                            id = secondID;
                            length = secondLength;
                        }
                        lastOffset += 2 + length;
                        offset = lastOffset;
                    }
                }
                Memory::HandleNode *node = Memory::HAlloc(length);
                memcpy(Memory::HLock(node), (u8 *)section + offset, length);
                Add(node, type, id, name, true);
            }
        }
        MainHeap()->Free(section);
        SetCurrentHouseInline(current);
    }
    if (!buffer)
        MainHeap()->Free(data);
    return status;
}

int NghResFile::ReadBothSection(void *buffer, bool a)
{
    if (IsSectionLoaded(1))
        return 1;
    EMC_OpStatus status = kEMC_Ok;
    void *data = buffer;
    if (!data)
        data = ReadSection(mLayout->GetSectionOffset(3), mLayout->GetSectionTotalSize(3), a, status);
    if (status == kEMC_Ok) {
        NghResFileSectionHeader *section = DecompressSection((NghResFileSectionHeader *)data, a);
        u32 count = section->mCount;
        void *tables = (u8 *)section + section->mHeaderSize;
        u32 *types = GetTableResArray(tables);
        u32 *offsets = GetStartOffsetArray(tables, count);
        u32 *lengths = GetChunkLengthArray(tables, count);
        u16 *ids = GetResIndexArray(tables, count);
        StackString<64> name;
        for (u32 i = 0; i < count; i++) {
            u32 type = *types++;
            u32 offset = *offsets++;
            u32 length = *lengths++;
            u16 id = *ids++;
            Memory::HandleNode *node = Memory::HAlloc(length);
            memcpy(Memory::HLock(node), (u8 *)section + offset, length);
            Add(node, type, id, name, true);
        }
        if (mStoreChecksum && field_0x10 == 0)
            m_uBothSectionChecksum = section->mChecksum;
        MainHeap()->Free(section);
    }
    if (!buffer)
        MainHeap()->Free(data);
    return status;
}

// Not matched: 33 of 85 words differ (72 in line). The game sets the status to 1 from a register
// kept across the loop and works out i * size again for the caller's buffer, where GCC keeps one
// running offset for both. Tried: the condition in the for, the size or the offset through
// locals, both operand orders, a conditional expression, and the buffer advanced in place.
#ifdef NON_MATCHING
int NghResFile::ReadThumbSection(void *buffer, bool a)
{
    if (IsSectionLoaded(2))
        return 1;
    if (!IsSectionLoaded(1))
        return 0;
    EMC_OpStatus status = kEMC_Ok;
    int count = s_nNumThumbnails;
    u32 size = mLayout->GetSubSectionSize(4);
    for (int i = 0; i < count; i++) {
        void *section;
        status = kEMC_Ok;
        if (buffer)
            section = i * size + (u8 *)buffer;
        else
            section = ReadSection(mLayout->GetSectionOffset(4) + i * size, size, a, status);
        if (status == kEMC_Ok)
            status = (EMC_OpStatus)ReadThumbSubSection(section, i, a);
        if (!buffer)
            MainHeap()->Free(section);
        if (status != kEMC_Ok)
            break;
    }
    return status;
}
#endif

int NghResFile::ReadThumbSubSection(void *data, int index, bool a)
{
    if (!data)
        return 0;
    if (!IsSectionLoaded(1))
        return 0;
    NghResFileSectionHeader *section = DecompressSection((NghResFileSectionHeader *)data, a);
    u32 offset = section->mHeaderSize;
    StackString<64> name;
    u32 compressed = section->mCompressedSize;
    u32 size = section->mSize;
    u16 id = index + 1;
    u32 guid = section->mCount;
    if (compressed) {
        Memory::HandleNode *node = Memory::HAlloc(size);
        memcpy(Memory::HLock(node), (u8 *)section + offset, size);
        if (guid) {
            StoreThumbGUID(index, guid);
            Add(node, 'thmb', id, name, true);
        }
    }
    MainHeap()->Free(section);
    return 1;
}

// ThumbnailCompresser's two functions, here because a file with nothing matched can't be verified.
// Not matched: Encode 41 of 90 words (59 in line) and Decode 34 of 77 (46 in line). The game
// compares the inner loop's index with a 3 kept in a register, which shifts the registers after
// it. Tried: the 3 in a local before the loop, both operand orders, index and bit as locals.
#ifdef NON_MATCHING
// Name ours. The size is an argument, or GCC would expand the memcpy.
static inline void CopyBytes(void *out, const void *data, int size)
{
    memcpy(out, data, size);
}

int ThumbnailCompresser::Encode(u8 *in, int size, u8 *out, int)
{
    if (size >= (int)Globs::pNghResFile->GetLayout()->GetSubSectionSize(4)) {
        *out++ = 2;
        CopyBytes(out, in, 0xc);
        CopyBytes(out + 0xc, in + 0xc, 0x400);
        u8 *alpha = out + 0x70c;
        memset(alpha, 0, 0x20);
        u32 *palette = (u32 *)(in + 0x40c);
        u8 *colors = out + 0x40c;
        int bytes = 3;
        for (int i = 0; i < 0x100; i++) {
            u32 color = palette[i];
            u8 *to = i * 3 + colors;
            for (int j = 0; j < bytes; j++)
                *to++ = (color & (0xff << (j * 8))) >> (j * 8);
            int index = i / 8;
            int bit = i % 8;
            if (color & 0xff000000)
                alpha[index] |= 1 << bit;
        }
        return 0x72d;
    } else if (size > 0) {
        *out = 0;
        memcpy(out + 1, in, size);
        return size + 1;
    } else {
        return 0;
    }
}

int ThumbnailCompresser::Decode(u8 *in, int size, u8 *out, int)
{
    if (size == 0)
        return 0;
    if (*in == 0) {
        int count = size - 1;
        memcpy(out, in + 1, count);
        return count;
    }
    if (*in == 2) {
        in++;
        CopyBytes(out, in, 0xc);
        CopyBytes(out + 0xc, in + 0xc, 0x400);
        u8 *alpha = in + 0x70c;
        u8 *colors = in + 0x40c;
        u32 *palette = (u32 *)(out + 0x40c);
        int bytes = 3;
        for (int i = 0; i < 0x100; i++) {
            u32 color = 0;
            u8 *from = i * 3 + colors;
            for (int j = 0; j < bytes; j++)
                color |= *from++ << (j * 8);
            if ((alpha[i / 8] >> (i % 8)) & 1)
                color |= 0x80000000;
            palette[i] = color;
        }
        return 0x80c;
    }
    return -1;
}
#endif
