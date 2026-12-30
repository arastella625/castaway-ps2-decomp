#ifndef ENGINE_RESOURCE_ERESPREFETCHFILE_H
#define ENGINE_RESOURCE_ERESPREFETCHFILE_H

// Keeps the vtable out of EResPrefetchFile.cpp, so it links by its address (0x505318).
#pragma interface

#include "base/core/EFile.h"

class EResourceManager;

// Wii: EResPrefetchFile (engine/resource), a file read out of a window of a resource manager's
// prefetched data; vtable 0x505318. Read (0x43FDB8) asks the manager for what lies outside the
// window. Field names ours.
class EResPrefetchFile : public EFile {
public:
    EResourceManager *mManager; // 0x2C  Read passes it to EResourceManager::ReadData
    u32 mWindowPos;             // 0x30  the read position inside the window
    u32 mWindowStart;           // 0x34
    u32 mWindowSize;            // 0x38
    u32 field_0x3c;             // 0x3C
    int mPosition;              // 0x40  the position in the whole file (Tell)

    virtual ~EResPrefetchFile();                        // 0x452AB0
    virtual void Destroy();                             // 0x452B28
    virtual u32 Read(void *buffer, u32 size);           // 0x43FDB8
    virtual u32 Write(const void *buffer, u32 size);    // 0x452B30
    virtual int Seek(int offset, SeekType type);        // 0x452B58
    virtual int Tell() const;                           // 0x452B50
    virtual bool Flush();                               // 0x452B38
    virtual int GetLastError() const;                   // 0x452B40
    virtual void *GetSystemHandle() const;              // 0x452B48

    inline u32 CopyFromWindow(void *buffer, u32 size);
};

#endif
