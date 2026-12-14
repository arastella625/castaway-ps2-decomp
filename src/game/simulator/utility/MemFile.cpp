#include "game/simulator/utility/MemFile.h"
#include "game/misc/CTGFileImpl.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"

int MemFile::Open(const StringBuffer &name)
{
    if (ValidFile())
        return -47;
    CTGFileManager *manager = GetCTGFileManager();
    CTGFile *file = manager->OpenFile(name.c_str(), false);
    mWritable = 1;
    mDirty = 0;
    if (file == 0)
        return -50;
    mName.copy(name);
    mPos = 0;
    mSize = file->GetSize();
    mCapacity = (mSize + 0x1000) & ~0xFFF;
    mData = (u8 *)MainHeap()->MallocAlignedWrapper(mCapacity, 0x40, 0, 0);
    if (mData == 0) {
        manager->ReleaseFile(file);
        return -50;
    }
    file->Read(mData, mSize);
    manager->ReleaseFile(file);
    return 0;
}

int MemFile::Flush()
{
    if (mData == 0)
        return -49;
    if (mWritable && mDirty) {
        CTGFile *file = GetCTGFileManager()->OpenFile(mName.c_str(), true);
        if (file == 0 && GetCTGFileManager()->CreateFile(mName.c_str()))
            file = GetCTGFileManager()->OpenFile(mName.c_str(), true);
        if (file) {
            file->WriteBytes(mData, mSize);
            file->SetSize(mSize);
            GetCTGFileManager()->ReleaseFile(file);
            mDirty = 0;
        }
    }
    return 0;
}

int MemFile::WriteBlock(const void *data, int *size)
{
    int result = 0;
    if (!ValidFile()) {
        result = -49;
    } else if (!mWritable) {
        result = -45;
    } else {
        u32 capacity = mPos + *size;
        if (capacity > mCapacity) {
            capacity = (capacity + 0x1000) & ~0xFFF;
            u8 *buffer = (u8 *)MainHeap()->MallocAlignedWrapper(capacity, 0x40, 0, 0);
            if (buffer == 0) {
                *size += mCapacity - capacity;
                if (*size < 0)
                    *size = 0;
                result = -46;
            } else {
                if (mData) {
                    memcpy(buffer, mData, mCapacity);
                    MainHeap()->Free(mData);
                }
                mData = buffer;
                mCapacity = capacity;
            }
        }
        memcpy(mData + mPos, data, *size);
        mPos += *size;
        if (*size) {
            mSize = mSize > mPos ? mSize : mPos;
            mDirty = 1;
        }
    }
    return result;
}

int MemFile::GetFileSize(int *size)
{
    if (!ValidFile())
        return -49;
    *size = mSize;
    return 0;
}

int MemFile::SetFileSize(int size)
{
    int result = 0;
    if (!ValidFile()) {
        result = -49;
    } else if (!mWritable) {
        result = -45;
    } else if (size < 0) {
        result = -50;
    } else {
        mPos = size;
        mSize = size;
    }
    return result;
}

int MemFile::Create(const StringBuffer &name)
{
    if (ValidFile())
        return -47;
    CTGFileManager *manager = GetCTGFileManager();
    if (manager->FileExists(name.c_str()))
        return -43;
    if (manager->CreateFile(name.c_str()))
        return 0;
    return -42;
}

int MemFile::Delete(const StringBuffer &name)
{
    if (ValidFile())
        return -47;
    CTGFileManager *manager = GetCTGFileManager();
    if (!manager->FileExists(name.c_str()))
        return -40;
    if (manager->DeleteFile(name.c_str()))
        return 0;
    return -39;
}

MemFile::MemFile()
{
    mDirty = 0;
    mWritable = 0;
    mData = 0;
    mSize = 0;
    mPos = 0;
    mCapacity = 0;
}

MemFile::~MemFile()
{
    if (mData)
        Close();
}

int MemFile::Close()
{
    int result = 0;
    ValidFile();
    if (mData) {
        if (mWritable && mDirty)
            Flush();
        MainHeap()->Free(mData);
        mData = 0;
    } else {
        result = -49;
    }
    return result;
}

int MemFile::ReadBlock(void *data, int *size)
{
    int result = 0;
    if (!ValidFile())
        return -49;
    int left = mSize - mPos;
    if (left < 0) {
        *size = 0;
        result = -48;
    } else {
        if (left < *size) {
            *size = left;
            result = -48;
        }
        memcpy(data, mData + mPos, *size);
        mPos += *size;
    }
    return result;
}

int MemFile::SetPos(int position)
{
    if (!ValidFile())
        return -49;
    if (position < 0)
        return -50;
    mPos = position;
    return 0;
}

int MemFile::ValidFile()
{
    return mData != 0;
}

int MemFile::GetFileName(StringBuffer &name)
{
    if (mData == 0)
        return -49;
    name.erase();
    name.append(mName, -1);
    return 0;
}

void MemFile::SetFileName(const StringBuffer &name)
{
    mName.erase();
    mName.append(name, -1);
}
