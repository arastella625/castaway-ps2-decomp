#include "base/core/EFileStream.h"
#include "base/core/EFileSystem.h"

EFileStream::~EFileStream()
{
    Close();
}

void EFileStream::Close()
{
    if (mOwnsFile && mFile)
        _eorFileSys.Destroy(mFile);
    mFile = 0;
}

// Without a buffer, the bytes are skipped.
int EFileStream::Read(void *buffer, int size)
{
    if (mFile) {
        if (buffer)
            return mFile->Read(buffer, size);
        return mFile->Seek(size, (EFile::SeekType)1) ? 0 : size;
    }
    return 0;
}

int EFileStream::Write(const void *buffer, int size)
{
    return mFile ? mFile->Write(buffer, size) : 0;
}

EFile *EFileStream::GetFile()
{
    return mFile;
}

int EFileStream::GetPos() const
{
    int position;
    if (!mFile)
        position = 0;
    else
        position = mFile->Tell();
    return position;
}
