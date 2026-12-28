#include "engine/core/EMemoryCard.h"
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

int MemoryCardCache::LoadCacheFromMemoryCard(const MemoryDevicePort_t &port, NghResFile *file)
{
    field_0x20 = false;
    int result;
    bool opened = false;
    do {
        result = _pMemoryCard->OpenForIO(NghResFile::s_saveFileName, port);
        if (result != 1)
            break;
        opened = true;
        u32 bufferSize = file->GetLayout()->mSectionMaxSize;
        char *buffer = (char *)ResourceHeap()->MallocAlignedWrapper(bufferSize, 0x40, 0, 0);
        NghSubSectionIterator it(file->GetLayout());
        u32 size;
        for (u32 offset = 0; (size = it.GetCurrSubSectionSize()) != 0; offset += size, it.Next()) {
            result = _pMemoryCard->LoadDataChunkS(NghResFile::s_saveFileName, port, size, offset, buffer);
            if (result != 1)
                break;
            NghResFile::SaveRecord record;
            NghResFile::RegistryID id;
            NghResFile::SectionID section;
            if (file->GetLayout()->IsOffsetARegistrySubSection(offset, id, section)) {
                record.mData = buffer;
                record.mSize = size;
                file->SectionLoadViaRegistry(id, section, record);
            } else if (!CacheNghSection(file->GetLayout(), buffer, offset, size, false)) {
                result = 0;
                break;
            }
        }
        ResourceHeap()->Free(buffer);
        if (result == 1) {
            file->mFileName.copy(NghResFile::s_saveFileName);
            file->field_0x10 = 0;
        }
    } while (0);
    if (opened)
        _pMemoryCard->CloseForIO(NghResFile::s_saveFileName, port);
    if (result != 1)
        mError = 3;
    else
        field_0x14 = true;
    return result;
}

int MemoryCardCache::SaveAllToMemoryCard(const MemoryDevicePort_t &port)
{
    if (!field_0x14 || !mHasConfig) {
        mError = 1;
        return 0;
    }
    int result;
    bool opened = false;
    do {
        result = _pMemoryCard->CreateFileS(NghResFile::s_saveFileName, port, GetTotalSaveGameSize());
        if (result != 1)
            break;
        result = Globs::pNghResFile->ValidateSaveGame(NghResFile::s_saveFileName, port, false);
        if (result != 1)
            break;
        result = _pMemoryCard->OpenForIO(NghResFile::s_saveFileName, port);
        if (result != 1)
            break;
        opened = true;
        u32 bufferSize = Globs::pNghResFile->GetLayout()->mSectionMaxSize;
        char *buffer = (char *)ResourceHeap()->MallocAlignedWrapper(bufferSize, 0x40, 0, 0);
        NghSubSectionIterator it(Globs::pNghResFile->GetLayout());
        u32 size;
        for (u32 offset = 0; (size = it.GetCurrSubSectionSize()) != 0; offset += size, it.Next()) {
            char *data = buffer;
            u32 count;
            bool registered = false;
            NghResFile::SaveRecord record;
            NghResFile::RegistryID id;
            NghResFile::SectionID section;
            if (Globs::pNghResFile->GetLayout()->IsOffsetARegistrySubSection(offset, id, section)) {
                registered = true;
                Globs::pNghResFile->SectionSaveViaRegistry(id, section, record);
                data = (char *)record.mData;
                count = record.mSize;
                // The card needs an aligned address.
                if ((u32)data & 0x3f) {
                    memcpy(buffer, data, count);
                    data = buffer;
                }
            } else if (GetSection(Globs::pNghResFile->GetLayout(), buffer, offset, size) == kEMC_Failed) {
                count = 0x200;
                memset(buffer, 0, 0x200);
            } else if (offset != 0 && offset != Globs::pNghResFile->GetLayout()->GetSectionOffset(1)) {
                count = ((NghResFileSectionHeader *)buffer)->GetSize();
            } else {
                count = size;
            }
            if (count != 0) {
                if (Globs::pNghResFile->GetLayout()->GetSectionOffset(1) != offset)
                    result = _pMemoryCard->SaveDataChunkS(NghResFile::s_saveFileName, port, count, offset, data);
                if (result != 1)
                    break;
            }
            if (registered)
                Globs::pNghResFile->SaveCompleteViaRegistry(id, section, record);
        }
        ResourceHeap()->Free(buffer);
    } while (0);
    if (opened)
        _pMemoryCard->CloseForIO(NghResFile::s_saveFileName, port);
    if (result == 1) {
        do {
            result = _pMemoryCard->SaveDataS(NghResFile::s_configFileName, port, 0x2000, mBuffer);
            if (result != 1)
                break;
            result = Globs::pNghResFile->ValidateSaveGame(NghResFile::s_saveFileName, port, true);
        } while (0);
    }
    _pMemoryCard->SetMemCardCopyProtection(port);
    if (result != 1)
        mError = 4;
    return result;
}

inline EMC_OpStatus MemoryCardCache::LoadConfigFromMemoryCard(const MemoryDevicePort_t &port)
{
    bool opened = false;
    int result = _pMemoryCard->OpenForIO(NghResFile::s_configFileName, port);
    if (result == 1) {
        opened = true;
        result = _pMemoryCard->LoadDataS(NghResFile::s_configFileName, port, 0x2000, mBuffer);
    }
    if (opened)
        _pMemoryCard->CloseForIO(NghResFile::s_configFileName, port);
    if (result != 1)
        mError = 3;
    else
        mHasConfig = true;
    return (EMC_OpStatus)result;
}

int MemoryCardCache::GetConfig(char *data, u32 size, const MemoryDevicePort_t &port)
{
    if (!mHasConfig) {
        if (!mBuffer) {
            mBuffer = ResourceHeap()->MallocAlignedWrapper(0x2000, 0x40, 0, 0);
            if (!mBuffer) {
                mError = 2;
                return 0;
            }
        }
        if (LoadConfigFromMemoryCard(port) == kEMC_Failed) {
            mError = 1;
            return 0;
        }
    }
    memcpy(data, mBuffer, size);
    return 1;
}
