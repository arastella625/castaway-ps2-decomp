#ifndef BASE_NGC_ENGCFILESYSTEM_H
#define BASE_NGC_ENGCFILESYSTEM_H

#pragma interface

#include "base/core/EFileSystem.h"

// Wii: ENgcFileSystem, what _eorFileSys really is; the PS2 class's name is not known.
class ENgcFileSystem : public EFileSystem {
public:
    ENgcFileSystem();                            // 0x3E19D8
    virtual ~ENgcFileSystem();                   // 0x3E1A10
    virtual bool Init(EFile::DeviceType device); // 0x3E1B68
    virtual bool InitHDDFileSystem();            // 0x3E1A68
    virtual bool HDDIsUnformatted();             // 0x3E1C40
};

#endif
