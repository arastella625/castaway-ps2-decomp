#ifndef BASE_NGC_ENGCFILESYSTEM_H
#define BASE_NGC_ENGCFILESYSTEM_H

#pragma interface

#include "base/core/EFileSystem.h"

// Wii: ENgcFileSystem, what _eorFileSys really is; the PS2 class's name is not known.
class ENgcFileSystem : public EFileSystem {
public:
    virtual bool Init(EFile::DeviceType device); // 0x3E1B68
};

#endif
