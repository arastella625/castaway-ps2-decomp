#ifndef BASE_CORE_EFILE_H
#define BASE_CORE_EFILE_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/types.h"

class EStorable;

// Wii: EFile, the engine's file interface. The slots are the Wii's (ENgcFile's vtable names
// the pure ones). PS2 keeps the vptr after the fields, at 0x28: TGAWriter::WriteFile reads it
// there and calls Write through slot 3 (+0x20). PS2 vtable 0x4FE708. The constructor (0x3D9B50)
// places the fields.
class EFile {
public:
    // Wii: EFile::DeviceType and EFile::AccessMode, EFileSystem::Create's flags. TGAWriter
    // passes device 2 and access 0x80000000 to write a file.
    enum DeviceType { DeviceType_Any = 0x80000000 };
    enum AccessMode { AccessMode_Any = 0x80000000 };
    // EFileSystem::ParseMode: bit 0 reads, bit 1 writes, bit 2 appends and bit 16 is set with "w".
    enum IOMode { IOMode_Any = 0x80000000 };
    // From the start, from here, from the end. The names are ours.
    enum SeekType { SeekType_Unnamed, SeekType_Current, SeekType_End };

    int mInStructure;      // 0x00  as in EStream, for reading only
    EStorable **mObjects;  // 0x04
    // These three start as 0x80000000, "any". Opening a file on PS2 stores them in this order.
    IOMode mIOMode;        // 0x08
    AccessMode mAccess;    // 0x0c
    DeviceType mDevice;    // 0x10
    int mFileSize;         // 0x14
    char mDrive[4];        // 0x18
    char *mPath;           // 0x1c
    char *mName;           // 0x20
    char mExtension[4];    // 0x24
    // vptr 0x28

    EFile();
    void *operator new(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }

    EStorable *ReadStructure(u32 count); // 0x3C6340
    void SetName(const char *path);      // 0x3C61E8: splits it into the four parts

    virtual ~EFile();
    virtual void Destroy() = 0;
    virtual u32 Read(void *buffer, u32 size) = 0;
    virtual u32 Write(const void *buffer, u32 size) = 0; // slot 3 (Wii: unsigned long, 32-bit there)
    virtual int Seek(int offset, SeekType type) = 0;
    virtual int Tell() const = 0;
    virtual bool Flush() = 0; // Wii: EResPrefetchFile's returns 1
    virtual int GetLastError() const = 0;
    virtual void *GetSystemHandle() const = 0;
    virtual u32 GetLSN();
    virtual void *Allocate(unsigned int &size);
};

EFile &operator>>(EFile &file, EStorable *&object); // 0x3D9D68

EFile &operator>>(EFile &file, EStorable &object);  // 0x3D9CD0

// Wii names, inlined on PS2.
inline EFile &operator>>(EFile &file, u32 &value)
{
    file.Read(&value, 4);
    return file;
}
inline EFile &operator>>(EFile &file, u16 &value)
{
    file.Read(&value, 2);
    return file;
}

// Cuts a path in four. Any of the last four may be null; the last three get 255 characters at most.
void SplitPath(const char *path, char *drive, char *directory, char *name, char *extension); // 0x3C6008

#endif
