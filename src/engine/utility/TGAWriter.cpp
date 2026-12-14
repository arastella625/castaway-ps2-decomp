#include "engine/utility/TGAWriter.h"
#include "base/core/EFileSystem.h"
#include "common/StringFunctions.h"
#include "game/simulator/core2/TreeStack.h"

// Device 2 and access 0x80000000, as both functions pass them to create a file for writing.
#define TGA_DEVICE ((EFile::DeviceType)2)
#define TGA_ACCESS ((EFile::AccessMode)0x80000000)

// Creates the file, keeps a copy of the header and writes it; the row buffer holds one row.
bool TGAWriter::OpenTGA(const char *name, TGA_INFO &info)
{
    u32 rowSize = info.mWidth * (info.mBitsPerPixel >> 3);
    mRow = MainHeap()->MallocWrapper(rowSize, 0);
    if (!mRow)
        return false;
    if (!_eorFileSys.Create(mFile, name, "w", TGA_DEVICE, TGA_ACCESS, 0)) {
        MainHeap()->Free(mRow);
        return false;
    }
    mInfo = info;
    SerializeTGAHeader(info, mRow);
    mFile->Write(mRow, 18);
    return true;
}

// PS2 only: the data cache is written back first (FlushCache(0)), so a buffer the DMA wrote
// is read from memory.
bool TGAWriter::WriteFile(const char *name, void *data, u32 size)
{
    FlushCache(0);
    bool ok = false;
    EFile *file = 0;
    if (_eorFileSys.Create(file, name, "w", TGA_DEVICE, TGA_ACCESS, 0)) {
        ok = file->Write(data, size) == size;
        _eorFileSys.Destroy(file);
    }
    return ok;
}
