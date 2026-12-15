#ifndef BASE_CORE_EFILESYSTEM_H
#define BASE_CORE_EFILESYSTEM_H

#include "common/types.h"
#include "base/core/EFile.h"

// Wii: EFileSystem. Only Destroy is declared. The name list calls 0x3DA0A8
// "EString::Empty"; Wii's Destroy__11EFileSystemFRP5EFile is the function that
// EResourceManager::CloseArchiveFile calls there, on _eorFileSys.
class EFileSystem {
public:
    // Wii: Create, slot 4; called on _eorFileSys it is a direct call. The name list's
    // "EString::operator+=" for 0x3C6858 is wrong: TGAWriter opens its file through it.
    bool Create(EFile *&file, const char *name, const char *mode, EFile::DeviceType device,
                EFile::AccessMode access, u32 flags); // 0x3C6858
    void Destroy(EFile *&file); // 0x3DA0A8: closes the file and clears the pointer
    // Wii names. EResourceManager::GetArchiveFile opens from the HDD cache only when both hold.
    bool HDDInitialized();    // 0x3DA158
    bool HDDTmpInitialized(); // 0x3DA170
    bool HDDReady();          // 0x3DA180: the word at +0x20 is 0xB. PS2 only; name ours.
};

extern EFileSystem _eorFileSys; // 0x5311B0

#endif
