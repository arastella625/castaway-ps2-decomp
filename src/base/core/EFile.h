#ifndef BASE_CORE_EFILE_H
#define BASE_CORE_EFILE_H

#include "common/types.h"

// Wii: EFile, the engine's file interface. The slots are the Wii's (ENgcFile's vtable names
// the pure ones). PS2 keeps the vptr after the fields, at 0x28: TGAWriter::WriteFile reads it
// there and calls Write through slot 3 (+0x20). The fields are not placed.
class EFile {
public:
    // Wii: EFile::DeviceType and EFile::AccessMode, EFileSystem::Create's flags. TGAWriter
    // passes device 2 and access 0x80000000 to write a file.
    enum DeviceType { DeviceType_Unnamed };
    enum AccessMode { AccessMode_Unnamed };
    enum SeekType { SeekType_Unnamed };

    u8 pad_0x0[0x28];
    // vptr 0x28

    virtual ~EFile();
    virtual void Destroy() = 0;
    virtual u32 Read(void *buffer, u32 size) = 0;
    virtual u32 Write(const void *buffer, u32 size) = 0; // slot 3 (Wii: unsigned long, 32-bit there)
    virtual int Seek(int offset, SeekType type) = 0;
    virtual int Tell() const = 0;
    virtual void Flush() = 0;
    virtual int GetLastError() const = 0;
    virtual void *GetSystemHandle() const = 0;
    virtual u32 GetLSN();
    virtual void *Allocate(unsigned int &size);
};

#endif
