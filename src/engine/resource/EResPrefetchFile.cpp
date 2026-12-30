#include "engine/resource/EResPrefetchFile.h"

// Wii: EResPrefetchFile's methods (engine/resource). Read is the only one with work in it.

EResPrefetchFile::~EResPrefetchFile()
{
    mWindowPos = 0;
    mManager = 0;
    mWindowStart = 0;
    mWindowSize = 0;
    field_0x3c = 0;
    mPosition = 0;
}

void EResPrefetchFile::Destroy()
{
}

u32 EResPrefetchFile::Write(const void *buffer, u32 size)
{
    return 0;
}

// Wii: only a move from the current position does anything. It stops at the end of the window
// but counts the whole offset in the file position.
int EResPrefetchFile::Seek(int offset, SeekType type)
{
    if (type == 0)
        return offset;
    u32 pos = mWindowPos + offset;
    u32 end = mWindowStart + mWindowSize;
    if (pos >= end) {
        if (end - mWindowPos == 0) {
            mPosition += offset;
        } else {
            mWindowPos = end;
            mPosition += offset;
        }
    } else {
        mWindowPos = pos;
        mPosition += offset;
    }
    return mPosition;
}

int EResPrefetchFile::Tell() const
{
    return mPosition;
}

bool EResPrefetchFile::Flush()
{
    return true;
}

int EResPrefetchFile::GetLastError() const
{
    return 0;
}

void *EResPrefetchFile::GetSystemHandle() const
{
    return 0;
}
