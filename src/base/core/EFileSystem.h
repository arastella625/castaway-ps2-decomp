#ifndef BASE_CORE_EFILESYSTEM_H
#define BASE_CORE_EFILESYSTEM_H

#include "common/types.h"

class EFile;

// Wii: EFileSystem. Only Destroy is declared. The name list calls 0x3DA0A8
// "EString::Empty"; Wii's Destroy__11EFileSystemFRP5EFile is the function that
// EResourceManager::CloseArchiveFile calls there, on _eorFileSys.
class EFileSystem {
public:
    void Destroy(EFile *&file); // 0x3DA0A8: closes the file and clears the pointer
};

extern EFileSystem _eorFileSys; // 0x5311B0

#endif
