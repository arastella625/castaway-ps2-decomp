#ifndef GAME_SIMULATOR_CORE_FILEALLOCATOR_H
#define GAME_SIMULATOR_CORE_FILEALLOCATOR_H

#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

// FileAllocator's functions, which every caller inlines. Apart from the class, since they need
// the whole of iResFile.
template <class T>
inline T *FileAllocator<T>::Get(const ResFileData *data)
{
    T *file = (T *)Find(data);
    if (!file) {
        file = new T;
        file->field_0x8 = (ResFileData *)data;
        ((iResFile *)file)->Open(*(const StringBuffer *)0, (iResFile::OpenFlags)0);
        if (!file->ValidFile()) {
            delete file;
            return 0;
        }
    }
    AddRef(file);
    return file;
}

template <class T>
inline bool FileAllocator<T>::Release(T *file)
{
    if (ReleaseRef(file)) {
        if (file->ValidFile())
            file->Close();
        delete file;
        return true;
    }
    return false;
}

#endif
