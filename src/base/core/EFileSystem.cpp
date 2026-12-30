#include "base/core/EFileSystem.h"
#include "base/core/EFixedString.h"

template <> void TArray<EFileSystem::FileCreator, TArrayDefaultAllocator>::Deallocate();

EFileSystem::EFileSystem() : EGlobalManagerClient(3)
{
    mInitialized = false;
    mHDDState = 4;
    mHDDTmpState = 4;
    field_0x20 = 4;
}

EFileSystem::~EFileSystem()
{
    if (!EGlobalManager::m_shutdownComplete)
        EGlobalManager::Shutdown();
}

void EFileSystem::ManagedShutdown()
{
    mCreators.Deallocate();
}

// Scores every creator and takes the best: 8 for the device, 4 for the mode, 2 for the access and
// 1 for the extension. A creator that takes any value scores nothing for it, and the wrong device
// or mode rules it out.
//
// NON_MATCHING: 2 of 101 words differ. The game loads the low half of 0x7FFFFFFF before it clears
// the array offset and ours does it after. Tried: the constant as ~0x80000000, one expression for
// the mask, i declared outside the loop, the locals in other orders, a pointer and raw indexing.
#ifdef NON_MATCHING
EFileSystem::CreateFunction EFileSystem::FindCreator(EFile::DeviceType device, EFile::IOMode mode,
                                                     EFile::AccessMode access, const char *extension) const
{
    int best = -1;
    int index = -1;
    mode = (EFile::IOMode)(mode & 0xFF);
    int count = mCreators.mCount;
    for (int i = 0; i < count; i++) {
        const FileCreator &creator = mCreators[i];
        int bits;
        bits = 8;
        if (creator.mDevice != device) {
            bits = 0x80000000;
            if ((u32)creator.mDevice == 0x80000000)
                bits = 0;
        }
        int score = bits;
        bits = 4;
        if (creator.mIOMode != mode) {
            bits = 0x80000000;
            if ((u32)creator.mIOMode == 0x80000000)
                bits = 0;
        }
        score |= bits;
        if (score >= 0) {
            bits = 2;
            if (creator.mAccess != access) {
                bits = 0x80000000;
                if ((u32)creator.mAccess == 0x80000000)
                    bits = 0;
            }
            score |= bits;
            score &= 0x7FFFFFFF;
            if (extension && *extension) {
                const char *text;
                if (*extension == '.')
                    text = extension + 1;
                else
                    text = extension;
                if (creator.mExtension[0] && strncmp(creator.mExtension, text, 3) == 0)
                    score |= 1;
            }
        }
        if (score > best) {
            best = score;
            index = i;
        }
    }
    CreateFunction create;
    if (index < 0) {
        __asm__("break 1");
        create = 0;
    } else {
        create = mCreators[index].mCreate;
    }
    return create;
}
#endif

bool EFileSystem::Access(const char *name, const char *mode, EFile::DeviceType device, EFile::AccessMode access)
{
    if (!mInitialized)
        Init(EFile::DeviceType_Any);
    bool found = false;
    EFile::IOMode ioMode;
    EFile *file;
    if (ParseMode(mode, ioMode)) {
        file = 0;
        if (device == EFile::DeviceType_Any)
            device = mDefaultDevice;
        ioMode = (EFile::IOMode)((int)ioMode & ~4);
        TString<260> path(name);
        CreateFunction create;
        {
            EFile::IOMode wanted = ioMode;
            TString<260> extension(path.ExtractExtension(TString<260>()));
            create = FindCreator(device, wanted, (EFile::AccessMode)2, extension.mText);
        }
        file = 0;
        if (create) {
            file = create(0, name, mode, device, (EFile::AccessMode)2, 0);
            found = file != 0;
            if (file)
                Destroy(file);
        }
    }
    return found;
}

bool EFileSystem::Create(EFile *&file, const char *name, const char *mode, EFile::DeviceType device,
                         EFile::AccessMode access, u32 flags)
{
    if (!mInitialized)
        Init(EFile::DeviceType_Any);
    bool created = false;
    EFile::IOMode ioMode;
    if (ParseMode(mode, ioMode)) {
        if (device == EFile::DeviceType_Any)
            device = mDefaultDevice;
        ioMode = (EFile::IOMode)((int)ioMode & ~4);
        TString<260> path(name);
        CreateFunction create;
        {
            EFile::IOMode wanted = ioMode;
            TString<260> extension(path.ExtractExtension(TString<260>()));
            create = FindCreator(device, wanted, access, extension.mText);
        }
        file = 0;
        file = create(0, name, mode, device, access, flags);
        created = file != 0;
    }
    return created;
}

void EFileSystem::Destroy(EFile *&file)
{
    file->Destroy();
    file = 0;
}

bool EFileSystem::Init(EFile::DeviceType device)
{
    if (!mInitialized) {
        if (!EGlobalManager::m_startupComplete)
            EGlobalManager::Startup();
        mDefaultDevice = device;
        mInitialized = true;
        return true;
    }
    return false;
}

bool EFileSystem::InitHDDFileSystem()
{
    return true;
}

bool EFileSystem::InitHDD(bool format, const char *name)
{
    return false;
}

bool EFileSystem::HDDInitialized()
{
    return mHDDState == 0xB;
}

bool EFileSystem::HDDTmpInitialized()
{
    return mHDDTmpState == 0xB;
}

bool EFileSystem::HDDIsUnformatted()
{
    return false;
}

// Always true; a creator that is there already is not added again.
bool EFileSystem::RegisterFileCreator(EFile::DeviceType device, EFile::IOMode mode, EFile::AccessMode access,
                                      const char *extension, CreateFunction create)
{
    FileCreator creator(create, device, mode, access, extension);
    for (int i = 0; i < mCreators.GetCount(); i++) {
        if (creator == mCreators[i])
            return true;
    }
    mCreators.Add(creator);
    return true;
}

// fopen's letters.
bool EFileSystem::ParseMode(const char *text, EFile::IOMode &mode)
{
    int bits = strchr(text, 'r') != 0;
    if (strchr(text, 'w'))
        bits |= 0x10002;
    if (strchr(text, 'a'))
        bits |= 6;
    if (strchr(text, '+'))
        bits |= 3;
    mode = (EFile::IOMode)bits;
    return true;
}

// Wii's names. They do nothing on PS2.
void EFileSystem::InitResetFileList()
{
}

void EFileSystem::AddFileToResetList(EFile *file)
{
}

void EFileSystem::DeleteFileFromResetList(EFile *file)
{
}

bool EFileSystem::HDDReady()
{
    return field_0x20 == 0xB;
}
