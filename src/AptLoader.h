#ifndef APTLOADER_H
#define APTLOADER_H

#include "AptSharedPtr.h"
#include "AptSingleList.h"

// Wii: AptLoader, which loads movies and lists the files that are loaded or loading.
class AptLoader {
public:
    AptSingleList<AptFile *> mFiles; // 0x0

    ~AptLoader(); // 0x3976E8

    // Takes a file off the list as it is deleted.
    void Invalidate(AptFile *file); // 0x397760
    // A counted pointer to every file. The size of the array is not checked.
    void GetFileVector(AptSharedPtr<AptFile> *files, int size)
    {
        int count = 0;
        for (AptSingleList<AptFile *>::Iterator it = mFiles.Begin(); it != mFiles.End(); ++it)
            files[count++] = AptSharedPtr<AptFile>(*it);
    }
    void CompleteLoad(AptSharedPtr<AptFile> file, void *a, void *b, void *c); // 0x397DA8
};

extern AptLoader *gpLoader; // 0x529940

#endif
