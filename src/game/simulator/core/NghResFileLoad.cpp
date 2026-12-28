#include "game/simulator/core/NghResFile.h"

#include "base/core/EFile.h"
#include "base/core/EFileSystem.h"
#include "base/ngc/ESleep.h"
#include "common/EGlobal.h"
#include "common/EString.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/utility/LZSSCompressor.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFileInline.h"
#include "game/simulator/core/ThumbnailCompresser.h"

extern "C" void FlushCache(int operation);

inline int NghResFile::ReadNghVersion(EFile *file) const
{
    u32 size = sizeof(NghResFileSectionHeader);
    int version = 0;
    int position = file->Tell();
    file->Seek(s_nghLayout11.GetSectionOffset(2), (EFile::SeekType)0);
    NghResFileSectionHeader *header = (NghResFileSectionHeader *)ResourceHeap()->MallocWrapper(size, 0);
    if (file->Read(header, size) == size)
        version = header->mVersion;
    ResourceHeap()->Free(header);
    file->Seek(position, (EFile::SeekType)0);
    return version;
}

int NghResFile::CopyDefaultNghToCache(const char *name)
{
    StackString<260> path;
    GetDefaultNghPath(name, path);
    EFile *file;
    // The Wii tries once; PS2 tries again every 10 milliseconds until the file opens.
    _eorFileSys.Create(file, path.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
    if (!file) {
        ESleep sleep;
        while (!file) {
            sleep.Sleep(10);
            _eorFileSys.Create(file, path.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
        }
    }
    int result;
    switch (ReadNghVersion(file)) {
    case 10:
        result = ConvertDefaultNghToVersion11(file);
        break;
    case 11:
        result = CopyDefaultNghToCache_Version11(file);
        break;
    default:
        result = 0;
        break;
    }
    _eorFileSys.Destroy(file);
    if (result != 1)
        return result;
    mFileName.copy(s_saveFileName);
    field_0x10 = 0;
    return result;
}

int NghResFile::LoadFromFile(const char *name)
{
    StackString<260> path;
    GetDefaultNghPath(name, path);
    EFile *file;
    // The Wii tries once; PS2 tries again every 10 milliseconds until the file opens.
    _eorFileSys.Create(file, path.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
    if (!file) {
        ESleep sleep;
        while (!file) {
            sleep.Sleep(10);
            _eorFileSys.Create(file, path.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
        }
    }
    Globs::pEORGlobals->BeginSaveGame();
    mFileName.copy(path.c_str());
    field_0x10 = 1;

    int result;
    FlushSection(0);
    {
        u32 size = mLayout->GetSectionTotalSize(2);
        char *buffer = new char[size];
        if (_pResLoader->ReadData(file, buffer, mLayout->GetSectionOffset(2), size, true, 0) != size) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
        result = ReadHostSection(buffer, false);
        delete[] buffer;
        if (result != 1) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
    }

    FlushSection(1);
    {
        u32 size = mLayout->GetSectionTotalSize(3);
        char *buffer = new char[size];
        if (_pResLoader->ReadData(file, buffer, mLayout->GetSectionOffset(3), size, true, 0) != size) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
        result = ReadBothSection(buffer, false);
        delete[] buffer;
        if (result != 1) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
    }

    FlushSection(2);
    {
        u32 size = mLayout->GetSectionTotalSize(4);
        char *buffer = new char[size];
        if (_pResLoader->ReadData(file, buffer, mLayout->GetSectionOffset(4), size, true, 0) != size) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
        result = ReadThumbSection(buffer, false);
        delete[] buffer;
        if (result != 1) {
            Globs::pEORGlobals->EndSaveGame();
            mFileName.erase();
            _eorFileSys.Destroy(file);
            return -1;
        }
    }

    FlushAllHouseContentsInline();
    Globs::pEORGlobals->EndSaveGame();
    _eorFileSys.Destroy(file);
    return 0;
}

// Everything is written through one block as large as the largest section, then the file is
// padded to the size of a whole save.
int NghResFile::SaveToFileInMemoryBlocks(const char *name)
{
    StackString<260> path;
    GetDefaultNghPath(name, path);
    EFile *file = 0;
    FlushCache(0);
    if (_eorFileSys.Create(file, path.c_str(), "wb", (EFile::DeviceType)2, EFile::AccessMode_Any, 0)) {
        int result;
        u32 size = mLayout->GetSectionTotalSize(2);
        if (mLayout->GetSectionTotalSize(3) > size)
            size = mLayout->GetSectionTotalSize(3);
        if (mLayout->GetSectionTotalSize(4) > size)
            size = mLayout->GetSectionTotalSize(4);
        if (mLayout->GetSubSectionSize(5) > size)
            size = mLayout->GetSubSectionSize(5);
        void *buffer = MainHeap()->MallocWrapper(size, 0);
        memset(buffer, 0, size);
        result = WriteHostSection(buffer);
        if (result != 1) {
            MainHeap()->Free(buffer);
            return -50;
        }
        file->Seek(mLayout->GetSectionOffset(2), (EFile::SeekType)0);
        file->Write(buffer, mLayout->GetSectionTotalSize(2));
        memset(buffer, 0, size);
        result = WriteBothSection(buffer);
        if (result != 1) {
            MainHeap()->Free(buffer);
            return -50;
        }
        file->Seek(mLayout->GetSectionOffset(3), (EFile::SeekType)0);
        file->Write(buffer, mLayout->GetSectionTotalSize(3));
        memset(buffer, 0, size);
        result = WriteThumbSectionInline(buffer);
        if (result != 1) {
            MainHeap()->Free(buffer);
            return -50;
        }
        file->Seek(mLayout->GetSectionOffset(4), (EFile::SeekType)0);
        file->Write(buffer, mLayout->GetSectionTotalSize(4));
        u32 current = GetCurrentHouse();
        for (u32 i = 0; i < sNumHouses; i++) {
            result = LoadHouseContents(i + 1, 0, false);
            if (result != 1) {
                MainHeap()->Free(buffer);
                return -50;
            }
            memset(buffer, 0, size);
            result = SaveHouseContents(i + 1, buffer);
            if (result != 1) {
                MainHeap()->Free(buffer);
                return -50;
            }
            file->Seek(mLayout->GetSectionOffset(5) + i * mLayout->GetSubSectionSize(5), (EFile::SeekType)0);
            file->Write(buffer, mLayout->GetSubSectionSize(5));
            if (i + 1 != current)
                FlushHouseContents(i + 1);
        }
        _eorFileSys.Destroy(file);
        FlushCache(0);
        if (_eorFileSys.Create(file, path.c_str(), "ab", (EFile::DeviceType)2, EFile::AccessMode_Any, 0)) {
            memset(buffer, 0, size);
            file->Seek(0, (EFile::SeekType)2);
            int left = Globs::pNghResFile->GetLayout()->GetTotalSize() - file->field_0x14;
            while (left > 0) {
                if (left > (int)size) {
                    file->Write(buffer, size);
                    left -= size;
                } else {
                    file->Write(buffer, left);
                    left = 0;
                }
            }
            _eorFileSys.Destroy(file);
        }
        MainHeap()->Free(buffer);
    } else {
        return -42;
    }
    return 0;
}

#ifdef NON_MATCHING
// Parked: 52 of 342 words differ, the length is right. Only registers: the game keeps the
// value of field_0x10 (known to be 1) for `status` and loads 1 again for the comparison and
// for GetSection's error, ours loads one 1 before the allocation and uses it for all three.
// Tried: 1, the field and a local for `status`, both orders of the read's comparison, a
// switch, two separate ifs.
int NghResFile::LoadHouseContents(u32 house, void *buffer, bool)
{
    if (AreHouseContentsLoaded(house))
        return 1;
    char *data = (char *)buffer;
    int status = 1;
    if (!data) {
        u32 size = mLayout->GetSubSectionSize(5);
        u32 offset = mLayout->GetSectionOffset(5) + (house - 1) * size;
        data = (char *)MainHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
        status = 0;
        int inFile = field_0x10;
        if (inFile == 1) {
            EFile *file;
            _eorFileSys.Create(file, mFileName.c_str(), "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
            if (file) {
                if (_pResLoader->ReadData(file, data, offset, size, true, 0) == size)
                    status = inFile;
                _eorFileSys.Destroy(file);
            }
        } else {
            // The header first, for the size of the rest.
            status = GetMemoryCardCache()->GetSection(mLayout, data, offset, 0x400);
            if (status) {
                size = ((NghResFileSectionHeader *)data)->GetSize();
                status = GetMemoryCardCache()->GetSection(mLayout, data, offset, size);
            }
        }
    }
    if (status == 1) {
        u32 current = GetCurrentHouse();
        SetCurrentHouseInline(house);
        NghResFileSectionHeader *packed = (NghResFileSectionHeader *)data;
        u32 headerSize = packed->mHeaderSize;
        u32 compressedSize = packed->mCompressedSize;
        if (VerifyChecksum(packed, compressedSize + headerSize) != 1)
            return -4;
        NghResFileSectionHeader *section = (NghResFileSectionHeader *)MainHeap()->MallocAlignedWrapper(
            packed->mHeaderSize + packed->mSize, 0x40, 0, 0);
        memcpy(section, packed, packed->mHeaderSize);
        switch (packed->mVersion) {
        case 10:
        case 11: {
            u32 unpacked = LZSSCompressor::Decode((u8 *)packed + packed->mHeaderSize, packed->mCompressedSize,
                                                  (u8 *)section + packed->mHeaderSize, packed->mSize);
            if (unpacked != packed->mSize) {
                MainHeap()->Free(section);
                return -4;
            }
            break;
        }
        default:
            return -4;
        }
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
        MainHeap()->Free(section);
        SetCurrentHouseInline(current);
    }
    if (!buffer)
        MainHeap()->Free(data);
    return status;
}
#endif

int NghResFile::CopyHouse(int house, NghResFile &from, int fromHouse)
{
    StackString<64> name;
    if (&from != this) {
        EString file;
        StackString<260> path;
        from.GetFileName(path);
        const char *text = path.c_str();
        {
            EString full(text);
            file = full.ExtractFilename();
        }
        if (from.LoadFromFile(file.c_str()))
            return 0;
    }
    int result = from.LoadHouseContents(fromHouse, 0, false);
    if (result != 1)
        return result;
    u32 i;
    for (i = 0; i < 6; i++) {
        DeleteList(mHouseLists[house - 1][i]);
        mHouseLists[house - 1][i] = 0;
    }
    u32 current = GetCurrentHouse();
    SetCurrentHouseInline(house);
    for (i = 0; i < 6; i++) {
        for (NghResNode *node = from.mHouseLists[fromHouse - 1][i]; node; node = node->mNext) {
            Add(node->mData, sHouseTypes[i], node->mID, name, true);
            node->mData = Memory::HDuplicate(node->mData);
        }
    }
    SetCurrentHouseInline(current);
    result = SaveHouseContents(house, 0);
    if (result != 1)
        return result;
    return WriteHostSection(0);
}

int NghResFile::WriteThumbSubSection(void *buffer, int index, u32 &a, u32 &b)
{
    u32 size = mLayout->GetSubSectionSize(4);
    NghResFileSectionHeader *section =
        (NghResFileSectionHeader *)MainHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
    memset(section, 0, size);
    bool found = true;
    Memory::HandleNode *node = 0;
    u32 dataSize;
    if (mThumbnails[index]) {
        node = GetByID('thmb', GetResIDFromThumbID(index), 0);
        if (node) {
            dataSize = Memory::HGetSize(node);
        } else {
            found = false;
            dataSize = 0;
        }
    } else {
        found = false;
        dataSize = 0;
    }
    NghResFileSectionHeader *header = (NghResFileSectionHeader *)MainHeap()->MallocAlignedWrapper(
        dataSize + sizeof(NghResFileSectionHeader), 0x40, 0, 0);
    header->mCompression = 2;
    header->mHeaderSize = sizeof(NghResFileSectionHeader);
    header->mSize = dataSize;
    header->mChecksum = 0;
    header->mVersion = mLayout->mVersion;
    header->mCount = 0;
    header->mCompressedSize = 0;
    a = dataSize;
    b = 0;
    if (found) {
        header->mCount = mThumbnails[index];
        u32 offset = header->mHeaderSize;
        offset = (offset + 3) & ~3;
        memcpy((u8 *)header + offset, Memory::HLock(node), Memory::HGetSize(node));
        u8 *out = (u8 *)section + header->mHeaderSize;
        int packed = ThumbnailCompresser::Encode((u8 *)header + header->mHeaderSize, header->mSize, out,
                                                 size - header->mHeaderSize);
        if (packed > 0) {
            header->mCompressedSize = packed;
            b = packed;
            memcpy(out - header->mHeaderSize, header, header->mHeaderSize);
            MainHeap()->Free(header);
            SetChecksum(section, section->GetSize());
        } else {
            MainHeap()->Free(header);
            return -4;
        }
    } else {
        memcpy(section, header, header->mHeaderSize);
        SetChecksum(section, section->GetSize());
        MainHeap()->Free(header);
    }
    int result;
    if (buffer) {
        memcpy(buffer, section, size);
        result = 1;
    } else {
        result = GetMemoryCardCache()->PutSection(mLayout, (char *)section,
                                                  mLayout->GetSectionOffset(4) + index * size, section->GetSize());
    }
    MainHeap()->Free(section);
    return result;
}
