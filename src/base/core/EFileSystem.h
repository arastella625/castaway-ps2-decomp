#ifndef BASE_CORE_EFILESYSTEM_H
#define BASE_CORE_EFILESYSTEM_H

#pragma interface

#include "common/types.h"
#include "base/core/EFile.h"
#include "base/core/EGlobalManager.h"
#include "base/core/TArray.h"
#include "common/StringFunctions.h"

// Wii: EFileSystem. Classes that read some kind of file register a function that makes one, and
// opening a file picks the best match for the device, the mode and the extension. PS2 vtable
// 0x4FE690. The name list calls Destroy "EString::Empty"; Wii's Destroy__11EFileSystemFRP5EFile
// is the function that EResourceManager::CloseArchiveFile calls there, on _eorFileSys.
class EFileSystem : public EGlobalManagerClient {
public:
    typedef EFile *(*CreateFunction)(EFile *file, const char *name, const char *mode, EFile::DeviceType device,
                                     EFile::AccessMode access, u32 flags);

    // Wii: EFileSystem::FileCreator. The three values may be "any".
    struct FileCreator {
        CreateFunction mCreate;    // 0x00
        EFile::DeviceType mDevice; // 0x04
        EFile::IOMode mIOMode;     // 0x08
        EFile::AccessMode mAccess; // 0x0c
        char mExtension[4];        // 0x10  without the dot; empty for any

        // The game clears four bytes, the size of the pointer and not of the entry.
        FileCreator() { memset(this, 0, sizeof(this)); }
        FileCreator(CreateFunction create, EFile::DeviceType device, EFile::IOMode mode, EFile::AccessMode access,
                    const char *extension)
        {
            mCreate = create;
            mDevice = device;
            mIOMode = mode;
            mAccess = access;
            mExtension[0] = 0;
            mExtension[1] = 0;
            mExtension[2] = 0;
            mExtension[3] = 0;
            if (extension) {
                const char *text = extension + 1;
                if (*extension != '.')
                    text = extension;
                strncpy(mExtension, text, 3);
                mExtension[3] = 0;
            }
        }
        bool operator==(const FileCreator &other) const
        {
            return mCreate == other.mCreate && mDevice == other.mDevice && mIOMode == other.mIOMode &&
                   mAccess == other.mAccess && *(int *)mExtension == *(int *)other.mExtension;
        }
    };

    TArray<FileCreator, TArrayDefaultAllocator> mCreators; // 0x04
    EFile::DeviceType mDefaultDevice;                      // 0x10
    int mInitialized;                                      // 0x14
    // 0xB means the hard disk is ready; 4 is the start value.
    int mHDDState;    // 0x18
    int mHDDTmpState; // 0x1c
    int field_0x20;   // 0x20

    EFileSystem();

    virtual ~EFileSystem();
    virtual void ManagedShutdown();
    // Whether the file can be opened.
    virtual bool Access(const char *name, const char *mode, EFile::DeviceType device, EFile::AccessMode access);
    // Called on _eorFileSys these are direct calls. The name list's "EString::operator+=" for
    // Create is wrong: TGAWriter opens its file through it.
    virtual bool Create(EFile *&file, const char *name, const char *mode, EFile::DeviceType device,
                        EFile::AccessMode access, u32 flags); // 0x3C6858
    virtual bool Init(EFile::DeviceType device);
    virtual bool InitHDD(bool format, const char *name);
    virtual bool InitHDDFileSystem();
    virtual bool HDDIsUnformatted();
    virtual void InitResetFileList();
    virtual void AddFileToResetList(EFile *file);
    virtual void DeleteFileFromResetList(EFile *file);
    virtual void ShutdownResetList();

    void Destroy(EFile *&file); // 0x3DA0A8: closes the file and clears the pointer
    // Wii names. EResourceManager::GetArchiveFile opens from the HDD cache only when both hold.
    bool HDDInitialized();    // 0x3DA158
    bool HDDTmpInitialized(); // 0x3DA170
    int GetHDDState();        // 0x3DA168, mHDDState. Name ours.

    CreateFunction FindCreator(EFile::DeviceType device, EFile::IOMode mode, EFile::AccessMode access,
                               const char *extension) const;
    bool RegisterFileCreator(EFile::DeviceType device, EFile::IOMode mode, EFile::AccessMode access,
                             const char *extension, CreateFunction create);
    bool ParseMode(const char *text, EFile::IOMode &mode);
    bool HDDReady();          // 0x3DA180: the word at +0x20 is 0xB. PS2 only; name ours.
};

extern EFileSystem _eorFileSys; // 0x5311B0

#endif
