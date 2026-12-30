#include "base/ngc/EPS2Files.h"
#include "base/core/EDiscStreams.h"
#include "base/core/EFileSystem.h"
#include "base/core/EFixedString.h"
#include "base/core/PathNames.h"
#include "common/StringFunctions.h"

// Sony's calls. The names are the library's; the addresses are matched to them by what the files
// here pass.
struct sceIoStat {
    u32 st_mode;
    u32 st_attr;
    u32 st_rest[14];
};
extern "C" {
int sceOpen(const char *name, int flags, ...);                // 0x486C80
int sceClose(int file);                                       // 0x486F10
int sceLseek(int file, int offset, int whence);               // 0x487088
int sceRead(int file, void *buffer, int size);                // 0x4872C8
int sceWrite(int file, const void *buffer, int size);         // 0x487538
int sceIoctl2(int file, int command, const void *argument, u32 argumentSize, void *result,
              u32 resultSize);                                // 0x4877F8
int sceChstat(const char *name, sceIoStat *stat, u32 fields); // 0x488110
int sceSync(const char *device, int flag);                    // 0x488368
}

// Our flags for each EFile::IOMode. 0x4FF000
extern int gOpenFlags[];
// A format for each device; it takes the slash and the name. 0x49FD88
extern const char *gDevicePathFormats[];

typedef TString<512> PathText;

void MakeDevicePath(PathText &path, const char *name, EFile::DeviceType device); // 0x3E1A70

EBufferedKernelFile::~EBufferedKernelFile() {}

void EBufferedKernelFile::Destroy()
{
    FreeBuffer();
    EKernelFile::Destroy();
}

u32 EBufferedKernelFile::Read(void *buffer, u32 size)
{
    u32 result = 0;
    if (size) {
        u32 start = mPosition;
        u32 left = size;
        char *to = (char *)buffer;
        do {
            FillBuffer();
            u32 count = ReadFromBuffer(to, left);
            left -= count;
            to += count;
        } while (left && mBufferSize == 0x1000);
        result = mPosition - start;
    }
    return result;
}

// Reads the block the position is in, unless it is there already.
bool EBufferedKernelFile::FillBuffer()
{
    int count = 0;
    u32 block = mPosition & ~0xFFFu;
    if (mBlock != block) {
        if (EKernelFile::Tell() != block)
            EKernelFile::Seek(block, SeekType_Unnamed);
        count = EKernelFile::Read(mBuffer, 0x1000);
        if (count > 0) {
            mBlock = block;
            mBufferSize = count;
        }
    }
    return count > 0;
}

u32 EBufferedKernelFile::ReadFromBuffer(void *buffer, u32 size)
{
    u32 offset = mPosition & 0xFFF;
    u32 count = mBufferSize - offset;
    if (size < count)
        count = size;
    if (count) {
        memcpy(buffer, mBuffer + offset, count);
        mPosition += count;
    }
    return count;
}

u32 EBufferedKernelFile::Write(const void *buffer, u32 size)
{
    return 0;
}

int EBufferedKernelFile::Seek(int offset, SeekType type)
{
    switch ((u32)type) {
    case SeekType_Unnamed:
        mPosition = offset;
        break;
    case SeekType_Current:
        mPosition = mPosition + offset;
        break;
    case SeekType_End:
        mPosition = mFileSize + offset;
        break;
    }
    return mPosition;
}

int EBufferedKernelFile::Tell() const
{
    return mPosition;
}

bool EBufferedKernelFile::Flush()
{
    return false;
}

void EBufferedKernelFile::FreeBuffer()
{
    MainHeap()->Free(mBuffer);
}

EDiscFile::~EDiscFile() {}

EFile *CreateDiscFile(EFile *file, const char *name, const char *mode, EFile::DeviceType device,
                      EFile::AccessMode access, u32 flags)
{
    bool created = file == 0;
    EFile *result = file;
    if (created)
        result = new EDiscFile;
    if (result) {
        if (((EDiscFile *)result)->Open(name, mode, device, access))
            return result;
        if (created)
            delete result;
        result = 0;
    }
    return result;
}

void EDiscFile::Destroy()
{
    Close();
    delete this;
}

u32 EDiscFile::GetLSN()
{
    return _discStreams.GetLSN(mHandle);
}

bool EDiscFile::Open(const char *name, const char *mode, DeviceType device, AccessMode access)
{
    PathText path;
    IOMode ioMode;
    bool result = false;
    MakeDevicePath(path, name, device);
    _eorFileSys.ParseMode(mode, ioMode);
    mHandle = _discStreams.Open(path.mText);
    if (mHandle) {
        mDevice = device;
        mAccess = access;
        mIOMode = ioMode;
        result = true;
        SetName(path.mText);
        mFileSize = _discStreams.GetInfo(mHandle, true).mSize;
    }
    return result;
}

void EDiscFile::Close()
{
    _discStreams.Close(mHandle);
    mHandle = 0;
    SetName("");
}

u32 EDiscFile::Read(void *buffer, u32 size)
{
    u32 result = 0;
    if (size) {
        result = _discStreams.Read(mHandle, size, buffer, mPosition);
        mPosition += result;
    }
    return result;
}

u32 EDiscFile::Write(const void *buffer, u32 size)
{
    return 0;
}

int EDiscFile::Seek(int offset, SeekType type)
{
    switch ((u32)type) {
    case SeekType_Unnamed:
        mPosition = offset;
        break;
    case SeekType_End:
        mPosition = (u32)(mFileSize + offset);
        break;
    case SeekType_Current:
        mPosition = offset + mPosition;
        break;
    }
    return mPosition;
}

bool EDiscFile::Flush()
{
    return false;
}

int EDiscFile::Tell() const
{
    return mPosition;
}

int EDiscFile::GetLastError() const
{
    return 0;
}

void *EDiscFile::GetSystemHandle() const
{
    return (void *)mHandle;
}

EKernelFile::~EKernelFile() {}

EFile *CreateKernelFile(EFile *file, const char *name, const char *mode, EFile::DeviceType device,
                      EFile::AccessMode access, u32 flags)
{
    bool created = file == 0;
    EFile *result = file;
    if (created)
        result = new EKernelFile;
    if (!((EKernelFile *)result)->Open(name, mode, device, access, flags)) {
        if (created)
            delete result;
        result = 0;
    }
    return result;
}

void EKernelFile::Destroy()
{
    Close();
    delete this;
}

void EKernelFile::Close()
{
    Check(sceClose(mHandle));
}

// Tries again for as long as it fails.
u32 EKernelFile::Read(void *buffer, u32 size)
{
    int result;
    do {
        result = Check(sceRead(mHandle, buffer, size));
    } while (result < 0);
    return result >= 0 ? result : 0;
}

u32 EKernelFile::Write(const void *buffer, u32 size)
{
    int result = Check(sceWrite(mHandle, buffer, size));
    return result >= 0 ? result : 0;
}

int EKernelFile::Seek(int offset, SeekType type)
{
    int whence;
    switch ((u32)type) {
    case SeekType_End:
        whence = 2;
        break;
    case SeekType_Current:
        whence = 1;
        break;
    case SeekType_Unnamed:
    default:
        whence = 0;
        break;
    }
    int result = Check(sceLseek(mHandle, offset, whence));
    return result >= 0 ? result : 0;
}

int EKernelFile::Tell() const
{
    int result = Check(sceLseek(mHandle, 0, 1));
    return result >= 0 ? result : 0;
}

// Only the two hard disk devices have anything to write out.
bool EKernelFile::Flush()
{
    if (mDevice == 0)
        return sceSync("pfs0:", 0) >= 0;
    if (mDevice == 1)
        return sceSync("pfs1:", 0) >= 0;
    return false;
}

void *EKernelFile::Allocate(unsigned int &size)
{
    return (void *)(sceIoctl2(mHandle, 0x7001, &size, 4, 0, 0) >= 0);
}

void *EKernelFile::GetSystemHandle() const
{
    return (void *)mHandle;
}

// The C library's error numbers as the engine's.
int EKernelFile::GetLastError() const
{
    switch (mError) {
    case 0:
        return 0;
    case 9: // EBADF
        return 2;
    case 22: // EINVAL
        return 3;
    case 5: // EIO
        return 4;
    case 12: // ENOMEM
        return 5;
    case 13: // EACCES
        return 6;
    case 17: // EEXIST
        return 7;
    case 2: // ENOENT
        return 8;
    case 19: // ENODEV
        return 9;
    case 30: // EROFS
        return 10;
    case 24: // EMFILE
        return 11;
    case 28: // ENOSPC
        return 12;
    default:
        return 13;
    }
}

bool EKernelFile::Open(const char *name, const char *mode, DeviceType device, AccessMode access, u32 attributes)
{
    PathText path;
    IOMode ioMode;
    bool result = false;
    MakeDevicePath(path, name, device);
    _eorFileSys.ParseMode(mode, ioMode);
    int flags = gOpenFlags[ioMode & 0xFF];
    if (ioMode & 0x10000)
        flags |= 0x400;
    int file = sceOpen(path.mText, flags, 0666);
    Check(file);
    mFileSize = sceLseek(file, 0, 2);
    if (GetLastError() == 0) {
        TString<260> upper(name);
        upper.MakeUpper();
        mHandle = file;
        mDevice = device;
        mAccess = access;
        mIOMode = ioMode;
        SetName(upper.mText);
        sceLseek(mHandle, 0, 0);
        if (attributes) {
            sceIoStat stat;
            stat.st_attr = attributes;
            sceChstat(path.mText, &stat, 2);
        }
        result = true;
    }
    return result;
}

// Names are upper case on every device, except for the saves.
void MakeDevicePath(PathText &path, const char *name, EFile::DeviceType device)
{
    const char *slash = "";
    if (*name != '\\' && *name != '/')
        slash = "/";
    TString<260> text(name);
    if (!strstr(name, "/Your Saves"))
        text.MakeUpper();
    Sprintf(path.mText, gDevicePathFormats[device], slash, text.mText);
    if ((u32)device < 2)
        BackslashesToSlashes(path.mText);
    else
        SlashesToBackslashes(path.mText);
}
