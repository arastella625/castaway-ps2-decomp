#ifndef APTLINKER_H
#define APTLINKER_H

#include "AptFile.h"
#include "AptSingleList.h"
#include "AptStringVector.h"

class AptCIH;

// Wii: AptLinkerThingy, 0x10 bytes: a clip that waits for a file.
class AptLinkerThingy {
public:
    int mRefCount;               // 0x0
    AptSharedPtr<AptFile> mFile; // 0x4
    AptCIH *mClip;               // 0x8
    bool mAttached;              // 0xC: whether the clip shows the movie (Wii IsAttachedToMovie)

    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }
};

// Wii: AptLinker, which connects loaded movies to the clips they were loaded into.
class AptLinker {
public:
    AptSingleList<AptSharedPtr<AptLinkerThingy> > mThingies; // 0x0
    AptStringVector<AptSharedPtr<AptFile> > mLoadedFiles;    // 0x4: the files that finished loading

    ~AptLinker(); // 0x363AE0
    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }

    void Update(); // 0x3981F0
    // Wii: loads a movie into the clip named target; no movie unloads what is there.
    void Load(const EAStringC &movie, EAStringC target); // 0x399198
    // The clip no longer waits.
    void CancelLoad(AptCIH *cih); // 0x399C48

    AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator findThingy(AptCIH *cih)
    {
        for (AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator it = mThingies.Begin(); it != mThingies.End();
             ++it) {
            if ((*it)->mClip == cih)
                return it;
        }
        return mThingies.End();
    }
    // Whether a clip waits for a movie that imports from this file.
    int isFileImported(AptSharedPtr<AptFile> file)
    {
        for (AptSingleList<AptSharedPtr<AptLinkerThingy> >::Iterator it = mThingies.Begin(); it != mThingies.End();
             ++it) {
            if ((*it)->mFile->isFileImported(file))
                return 1;
        }
        return 0;
    }
};

extern AptLinker *gpLinker; // 0x529944

#endif
