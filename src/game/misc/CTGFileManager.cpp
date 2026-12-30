#include "game/misc/CTGFileImpl.h"

extern "C" EFILE *efopen(const char *name, const char *mode); // 0x3E1C50

inline CTGFileImpl::CTGFileImpl(EFILE *file, const StringBuffer &name)
{
    mFile = file;
    mName.copy(name);
}

CTGFile *CTGFileManager::OpenFile(const char *name, bool writable)
{
    StackString<260> path(name);
    EFILE *file = efopen(name, writable ? "r+b" : "rb");
    if (file)
        return new CTGFileImpl(file, path);
    return 0;
}

void CTGFileManager::ReleaseFile(CTGFile *file)
{
    delete file;
}

bool CTGFileManager::CreateFile(const char *name)
{
    return true;
}

bool CTGFileManager::DeleteFile(const char *name)
{
    return true;
}

bool CTGFileManager::FileExists(const char *name)
{
    EFILE *file = efopen(name, "rb");
    if (file)
        efclose(file);
    return file != 0;
}
