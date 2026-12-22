#include "engine/resource/EResPrefetchFile.h"
#include "game/level/EResourceManager.h"

// Wii: EResPrefetchFile's methods (engine/resource).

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

// Parked: 81 words, the game's size, and 74 of them line up. In the first copy GCC gives the byte
// count a2 and the output pointer a3; the game has them the other way round. Tried: the count as
// for, while and do loops, the two declared in either order, the increments in every order, a u8 *
// argument, char pointers, and the loop written out in Read.
#ifdef NON_MATCHING
// Copies bytes out of the window and returns how many. Name ours.
inline u32 EResPrefetchFile::CopyFromWindow(void *buffer, u32 size)
{
    u8 *out = (u8 *)buffer;
    u32 i;
    for (i = 0; i < size; i++) {
        *out++ = *(u8 *)mWindowPos++;
        mPosition++;
    }
    return i;
}

// Copies what the window still has and asks the manager for the rest.
u32 EResPrefetchFile::Read(void *buffer, u32 size)
{
    if (!size)
        return 0;

    u32 read;
    if (mWindowPos + size >= mWindowStart + mWindowSize) {
        u32 left = mWindowStart + mWindowSize - mWindowPos;
        u32 rest = size - left;
        if (!left) {
            read = mManager->ReadData(buffer, mPosition, size);
            mPosition += size;
        } else {
            read = CopyFromWindow(buffer, left);
            if (rest) {
                // BUG: reads to the start of the buffer, over what the window gave (Wii too).
                mManager->ReadData(buffer, mPosition, rest);
                read += rest;
            }
            mPosition += rest;
        }
    } else {
        read = CopyFromWindow(buffer, size);
    }
    return read;
}
#endif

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
