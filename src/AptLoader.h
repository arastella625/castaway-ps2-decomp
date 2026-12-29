#ifndef APTLOADER_H
#define APTLOADER_H

#include "AptSharedPtr.h"
#include "AptSingleList.h"

// Wii: AptLoader, which loads movies and lists the files that are loaded or loading.
class AptLoader {
public:
    AptSingleList<AptFile *> mFiles; // 0x0

    ~AptLoader(); // 0x3976E8

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }

    // Wii: findFile; the file with a name, or none.
    AptSharedPtr<AptFile> findFile(const EAStringC &name); // 0x397648
    // Tells the linker that a file and what it imports are ready.
    void notify(AptSharedPtr<AptFile> file); // 0x397840
    // The file, if it is ready to play.
    AptSharedPtr<AptFile> IsLoaded(const EAStringC &name); // 0x3978A0
    // Puts a file on the list, unless it is there; Update asks the game for it.
    AptSharedPtr<AptFile> Load(const EAStringC &name);        // 0x397948
    int AllImportsAvailable(AptSharedPtr<AptFile> file);      // 0x397AA0
    void Update();                                            // 0x397BD8
    void CancelPreloadedAnimation(const EAStringC &name);     // 0x397E80

    // Takes a file off the list as it is deleted.
    void Invalidate(AptFile *file); // 0x397760
    // A counted pointer to every file. The size of the array is not checked.
    void GetFileVector(AptSharedPtr<AptFile> *files, int size)
    {
        int count = 0;
        for (AptSingleList<AptFile *>::Iterator it = mFiles.Begin(); it != mFiles.End(); ++it)
            files[count++] = AptSharedPtr<AptFile>(*it);
    }
    // The game has read the file: resolves the pointers in it.
    void CompleteLoad(AptSharedPtr<AptFile> file, void *data, void *header, void *handle); // 0x397DA8
};

extern AptLoader *gpLoader; // 0x529940

#endif
