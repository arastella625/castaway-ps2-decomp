#include "base/core/EFile.h"
#include "common/EGlobal.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/utility/LZSSCompressor.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFileInline.h"

// The size of a list's resources, each starting on a word, and how many there are.
inline int NghResFile::CalculateDataSizeForList(NghResNode *node, int &count)
{
    int size = 0;
    int found = 0;
    for (; node; node = node->mNext) {
        if (node->mData) {
            size = (size + 3) & 0xfffffffc;
            size += Memory::HGetSize(node->mData);
            found++;
        }
    }
    count = found;
    return size;
}

// Copies a list's resources into the block, with their entries in the four tables.
inline void NghResFile::WriteList(char *block, u32 type, u32 *&types, u32 *&offsets, u32 *&lengths,
                                  u16 *&indices, u32 &offset, u32 &headerSize)
{
    for (NghResNode *node = *FindListByResType(type); node; node = node->mNext) {
        if (node->mData) {
            *types++ = type;
            offset = (offset + 3) & 0xfffffffc;
            *offsets++ = offset;
            memcpy(block + offset, Memory::HLock(node->mData), Memory::HGetSize(node->mData));
            offset += Memory::HGetSize(node->mData);
            *lengths++ = Memory::HGetSize(node->mData);
            *indices++ = node->mID;
            headerSize += 14;
        }
    }
}

// Packs a house's lists into one compressed section, for the caller's buffer or the memory card
// cache. 0 when the house isn't loaded, -4 when it doesn't fit.
int NghResFile::SaveHouseContents(u32 house, void *buffer)
{
    if (!AreHouseContentsLoaded(house))
        return 0;
    u32 oldHouse = GetCurrentHouse();
    SetCurrentHouseInline(house);
    u32 sectionSize = mLayout->GetSubSectionSize(5);
    char *section = (char *)MainHeap()->MallocAlignedWrapper(sectionSize, 0x40, 0, 0);
    memset(section, 0, sectionSize);

    int count;
    int dataSize = (CalculateDataSizeForList(*FindListByResType('Arry'), count) + 3) & 0xfffffffc;
    int arrays = count;
    dataSize += CalculateDataSizeForList(*FindListByResType('objt'), count);
    dataSize = (dataSize + 3) & 0xfffffffc;
    int total = arrays + count;
    dataSize += CalculateDataSizeForList(*FindListByResType('ObjM'), count);
    dataSize = (dataSize + 3) & 0xfffffffc;
    total += count;
    dataSize += CalculateDataSizeForList(*FindListByResType('DUMP'), count);
    dataSize = (dataSize + 3) & 0xfffffffc;
    total += count;

    int tableSize = total * 14;
    tableSize = (tableSize + 3) & 0xfffffffc;
    int start = tableSize + 0x1c;
    char *block = (char *)MainHeap()->MallocAlignedWrapper(dataSize + start, 0x40, 0, 0);
    NghResFileSectionHeader *header = (NghResFileSectionHeader *)block;
    header->mCompression = 3;
    header->mHeaderSize = 0x1c;
    header->mSize = dataSize + tableSize;
    header->mCompressedSize = 0;
    header->mChecksum = 0;
    header->mVersion = mLayout->mVersion;
    header->mCount = total;
    u32 headerSize = 0x1c;
    u32 offset = start;
    u32 *types = GetTableResArray(block + 0x1c);
    u32 *offsets = GetStartOffsetArray(block + headerSize, total);
    u32 *lengths = GetChunkLengthArray(block + headerSize, total);
    u16 *indices = GetResIndexArray(block + headerSize, total);
    WriteList(block, 'Arry', types, offsets, lengths, indices, offset, headerSize);
    WriteList(block, 'objt', types, offsets, lengths, indices, offset, headerSize);
    WriteList(block, 'ObjM', types, offsets, lengths, indices, offset, headerSize);
    WriteList(block, 'DUMP', types, offsets, lengths, indices, offset, headerSize);

    char *out = section + header->mHeaderSize;
    int encoded = LZSSCompressor::Encode((u8 *)block + header->mHeaderSize, header->mSize, (u8 *)out,
                                         sectionSize - header->mHeaderSize);
    if (encoded > 0) {
        header->mCompressedSize = encoded;
        memcpy(out - header->mHeaderSize, block, header->mHeaderSize);
        MainHeap()->Free(block);
        SetChecksum((NghResFileSectionHeader *)section, ((NghResFileSectionHeader *)section)->GetSize());
    } else {
        MainHeap()->Free(block);
        MainHeap()->Free(section);
        return -4;
    }

    int result;
    u32 size = ((NghResFileSectionHeader *)section)->GetSize();
    if (buffer) {
        memcpy(buffer, section, sectionSize);
        result = 1;
    } else {
        u32 at = mLayout->GetSectionOffset(5) + (house - 1) * sectionSize;
        result = GetMemoryCardCache()->PutSection(mLayout, section, at, size);
    }
    MainHeap()->Free(section);
    SetCurrentHouseInline(oldHouse);
    return result;
}

#ifdef NON_MATCHING
// 0x20D038, 434 words, 21 of them different. The game keeps the file's length in s3 as well as in
// `left`'s stack slot, and case 5 reads the subsection before the layout's table. Tried: a second
// variable for the length, and eight spellings of case 5's offset.
// Reads the neighbourhood the game ships with, a file with the layout saves have now, into the
// memory card cache.
int NghResFile::CopyDefaultNghToCache_Version11(EFile *file)
{
    int result = 1;
    SetLayout(&s_nghLayout11);
    Globs::pEORGlobals->BeginSaveGame();
    int length = file->mFileSize;
    int left = length;
    u32 bufferSize = mLayout->mSectionMaxSize;
    char *buffer = (char *)MainHeap()->MallocAlignedWrapper(bufferSize, 0x40, 0, 0);
    int offset = 0;
    NghSubSectionIterator it(mLayout);
    FlushSection(0);
    FlushSection(1);
    FlushSection(2);
    FlushAllHouseContentsInline();
    while (left > 0) {
        u32 size = it.GetCurrSubSectionSize();
        if (size == 0)
            break;
        if (size != _pResLoader->ReadData(file, buffer, offset, size, true, 0)) {
            result = 0;
            break;
        }
        switch (it.GetCurrSection()) {
        case 0:
        case 1:
            result = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, buffer,
                                                             s_nghLayout11.GetSectionOffset(it.GetCurrSection()),
                                                             size, false);
            break;
        case 2:
            ReadHostSection(buffer, false);
            result = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, buffer,
                                                             s_nghLayout11.GetSectionOffset(it.GetCurrSection()),
                                                             size, true);
            break;
        case 3:
            ReadBothSection(buffer, false);
            GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, buffer,
                                                             s_nghLayout11.GetSectionOffset(it.GetCurrSection()),
                                                             size, true);
            break;
        case 4: {
            ReadThumbSubSection(buffer, it.GetCurrSubSection(), false);
            u32 at = s_nghLayout11.GetSectionOffset(it.GetCurrSection())
                     + it.GetCurrSubSection() * it.GetCurrSubSectionSize();
            GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, buffer, at, size, true);
            break;
        }
        case 5: {
            int house = it.GetCurrSubSection();
            u32 at = s_nghLayout11.GetSectionOffset(it.GetCurrSection()) + s_nghLayout11.GetSubSectionSize(it.GetCurrSection()) * house;
            result = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, buffer, at, size, true);
            break;
        }
        case 6:
        case 7:
            break;
        default:
            result = 0;
            break;
        }
        if (!result)
            break;
        offset += size;
        left -= size;
        it.Next();
    }
    MainHeap()->Free(buffer);
    Globs::pEORGlobals->EndSaveGame();
    return result;
}
#endif
