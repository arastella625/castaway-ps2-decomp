// The game calls the copies of the map iterator's functions here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

iResFile *FileList::Find(const ResFileData *data)
{
    const ResFile *key = (const ResFile *)data;
    Files::iterator it = mFiles.find(key);
    if (it != mFiles.end())
        return (*it).second.mFile;
    return 0;
}

void FileList::AddRef(iResFile *file)
{
    const ResFile *data = (const ResFile *)file->GetResFileData();
    Files::iterator it = mFiles.find(data);
    if (it != mFiles.end()) {
        FileRec &record = (*it).second; // never used, on the Wii either
        (*it).second.mCount++;
    } else {
        FileRec record;
        record.mFile = file;
        record.mCount = 1;
        mFiles[data] = record;
    }
}

bool FileList::ReleaseRef(iResFile *file)
{
    const ResFile *data = (const ResFile *)file->GetResFileData();
    Files::iterator it = mFiles.find(data);
    if (it != mFiles.end()) {
        if (--(*it).second.mCount == 0) {
            mFiles.erase(it);
            return true;
        }
    }
    return false;
}
