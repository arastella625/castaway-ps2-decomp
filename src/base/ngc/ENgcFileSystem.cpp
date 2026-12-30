#include "base/ngc/ENgcFileSystem.h"
#include "base/core/EDiscStreams.h"

// PS2 has a class for files on the disc (0x38 bytes) and one for files the kernel opens, the
// development computer's among them (0x34); these are their creators. Names ours.
EFile *CreateDiscFile(EFile *file, const char *name, const char *mode, EFile::DeviceType device,
                      EFile::AccessMode access, u32 flags); // 0x3E11C0
EFile *CreateKernelFile(EFile *file, const char *name, const char *mode, EFile::DeviceType device,
                      EFile::AccessMode access, u32 flags); // 0x3E15B0

ENgcFileSystem::ENgcFileSystem() {}

ENgcFileSystem::~ENgcFileSystem()
{
    if (!EGlobalManager::m_shutdownComplete)
        EGlobalManager::Shutdown();
}

bool ENgcFileSystem::InitHDDFileSystem()
{
    return false;
}

bool ENgcFileSystem::HDDIsUnformatted()
{
    return mHDDState == 3;
}

// Files are read from the disc; only writing goes elsewhere.
bool ENgcFileSystem::Init(EFile::DeviceType device)
{
    if (!_discStreams.Init(30, 50))
        return false;
    if (device == EFile::DeviceType_Any)
        device = (EFile::DeviceType)3;
    bool result = EFileSystem::Init(device);
    if (result) {
        RegisterFileCreator(EFile::DeviceType_Any, EFile::IOMode_Any, EFile::AccessMode_Any, 0,
                            CreateDiscFile);
        RegisterFileCreator(EFile::DeviceType_Any, (EFile::IOMode)2, EFile::AccessMode_Any, 0,
                            CreateKernelFile);
        RegisterFileCreator(EFile::DeviceType_Any, (EFile::IOMode)3, EFile::AccessMode_Any, 0,
                            CreateKernelFile);
    }
    return result;
}
