#ifndef BASE_CORE_EFILESTREAM_H
#define BASE_CORE_EFILESTREAM_H

#pragma interface

#include "base/core/EStream.h"

// Wii: EFileStream, a stream over a file. PS2 vtable 0x4FE648.
class EFileStream : public EStream {
public:
    EFile *mFile;   // 0x1c
    int field_0x20; // 0x20
    int mOwnsFile;  // 0x24

    virtual ~EFileStream();
    virtual EFile *GetFile();
    virtual int GetPos() const;
    virtual int Read(void *buffer, int size);
    virtual int Write(const void *buffer, int size);

    void Close();
};

#endif
