#include "engine/core/EMemoryCard.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/NghResFile.h"

// Writes the text that says a save is whole, or clears it before the save is written.
int NghResFile::ValidateSaveGame(const char *name, const MemoryDevicePort_t &port, bool valid) const
{
    u32 offset = mLayout->GetSectionOffset(1);
    u32 size = mLayout->GetSubSectionSize(1);
    void *buffer = ResourceHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
    if (valid)
        memcpy(buffer, s_ValidationValue, size);
    else
        memset(buffer, 0, size);
    int result = _pMemoryCard->OpenForIO(name, port);
    if (result == 1) {
        result = _pMemoryCard->SaveDataChunkS(name, port, size, offset, buffer);
        _pMemoryCard->CloseForIO(name, port);
    }
    ResourceHeap()->Free(buffer);
    return result;
}

int NghResFile::IsSaveGameValid(const char *name, const MemoryDevicePort_t &port, bool &valid)
{
    valid = true;
    u32 offset = s_nghLayout11.GetSectionOffset(1);
    u32 size = s_nghLayout11.GetSectionTotalSize(1);
    void *buffer = ResourceHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
    int result = _pMemoryCard->OpenForIO(name, port);
    if (result == 1) {
        result = _pMemoryCard->LoadDataChunkS(name, port, size, offset, buffer);
        if (result != 1) {
            valid = false;
            result = 1;
        } else if (memcmp(buffer, s_ValidationValue, strlen(s_ValidationValue)) == 0) {
            valid = true;
        } else {
            valid = false;
        }
        _pMemoryCard->CloseForIO(name, port);
    }
    ResourceHeap()->Free(buffer);
    return result;
}
