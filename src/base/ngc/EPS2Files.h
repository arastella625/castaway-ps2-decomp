#ifndef BASE_NGC_EPS2FILES_H
#define BASE_NGC_EPS2FILES_H

#pragma interface

#include "base/core/EFile.h"

// The PS2's file classes. All names here are ours: the Wii has its own in their place (ENgcFile,
// EWiicorderFile).

// A file on the disc, read through the sound streams' reader. 0x38 bytes. PS2 vtable 0x4FED38.
class EDiscFile : public EFile {
public:
    int mHandle;   // 0x2c
    unsigned long mPosition; // 0x30

    EDiscFile() : mHandle(0), mPosition(0) {}

    virtual ~EDiscFile();                                // 0x3E1160
    virtual void Destroy();                              // 0x3E12B0
    virtual u32 Read(void *buffer, u32 size);            // 0x3E1460
    virtual u32 Write(const void *buffer, u32 size);     // 0x3E14C0
    virtual int Seek(int offset, SeekType type);         // 0x3E14C8
    virtual int Tell() const;                            // 0x3E1528
    virtual bool Flush();                                // 0x3E1520
    virtual int GetLastError() const;                    // 0x3E1540
    virtual void *GetSystemHandle() const;               // 0x3E1548
    virtual u32 GetLSN();                                // 0x3E12F0

    bool Open(const char *name, const char *mode, DeviceType device, AccessMode access); // 0x3E1318
    void Close();                                        // 0x3E1418
};

// A file the kernel opens: the development computer, the hard disk. 0x34 bytes. PS2 vtable
// 0x4FEE08.
class EKernelFile : public EFile {
public:
    int mHandle;        // 0x2c  negative when it isn't open
    mutable int mError; // 0x30  the last call's error, positive

    EKernelFile() : mHandle(-1), mError(0) {}

    virtual ~EKernelFile();                              // 0x3E1550
    virtual void Destroy();                              // 0x3E16B8
    virtual u32 Read(void *buffer, u32 size);            // 0x3E1738
    virtual u32 Write(const void *buffer, u32 size);     // 0x3E17B8
    virtual int Seek(int offset, SeekType type);         // 0x3E17F8
    virtual int Tell() const;                            // 0x3E1868
    virtual bool Flush();                                // 0x3E18B0
    virtual int GetLastError() const;                    // 0x3E1948
    virtual void *GetSystemHandle() const;               // 0x3E1940
    virtual void *Allocate(unsigned int &size);          // 0x3E1908

    bool Open(const char *name, const char *mode, DeviceType device, AccessMode access, u32 attributes); // 0x3E0B18
    void Close();                                        // 0x3E16F8

    // Notes the error of a call that returns it as a negative number.
    int Check(int result) const
    {
        mError = result >= 0 ? 0 : -result;
        return result;
    }
};

// The same with a 4 KB block kept in memory, for reading only. PS2 vtable 0x4FEDA0.
class EBufferedKernelFile : public EKernelFile {
public:
    char *mBuffer;        // 0x34
    u32 mPosition;        // 0x38
    u32 mBlock;           // 0x3c  where in the file the buffer is from
    u32 mBufferSize;      // 0x40

    virtual ~EBufferedKernelFile();                      // 0x3E0EC0
    virtual void Destroy();                              // 0x3E0F20
    virtual u32 Read(void *buffer, u32 size);            // 0x3E0F50
    virtual u32 Write(const void *buffer, u32 size);     // 0x3E10D0
    virtual int Seek(int offset, SeekType type);         // 0x3E10D8
    virtual int Tell() const;                            // 0x3E0EB0
    virtual bool Flush();                                // 0x3E1118

    bool FillBuffer();                                   // 0x3E0FE0
    u32 ReadFromBuffer(void *buffer, u32 size);          // 0x3E1068
    void FreeBuffer();                                   // 0x3E1128
};

#endif
