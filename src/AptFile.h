#ifndef APTFILE_H
#define APTFILE_H

#include "AptValueGCAllocator.h"
#include "AptSharedPtr.h"
#include "EAStringC.h"

class AptCharacter;

// Wii: AptConstFile, the constants that come with a movie file. The pointers are offsets in
// the file: mMovie from the movie data, mConstants from this struct.
struct AptConstant {
    int mType; // 0x0: 1 a string, 3 undefined, 4 a register, 5 a boolean, 6 a float, 7 an
               // integer, 8 an index into the dictionary
    union {
        const char *mString; // 0x4: an offset from the AptConstFile
        int mInteger;
        float mFloat;
    };
};

struct AptConstFile {
    u8 pad_0x0[0x14];
    AptCharacter *mMovie; // 0x14: the movie itself
    int field_0x18;       // 0x18
    AptConstant *mConstants; // 0x1C
};

// Wii: AptFile, a movie file, 0x18 bytes, counted by AptSharedPtr.
class AptFile {
public:
    enum State {
        State_1 = 1, // on the loader's list, not asked for yet
        State_2,     // asked for: the game's load callback has been called
        State_3,     // 3 to 5: the movie's data is in memory and its pointers are resolved
        State_4,     // its imports are loaded and linked too; AptUpdateZombieVector gives it
                     // back to a movie whose clip has gone
        State_5
    };

    int mRefCount;         // 0x00: AptSharedPtrIncRef counts it
    EAStringC mName;       // 0x04
    State mState;          // 0x08
    void *mData;           // 0x0C: the file as loaded
    AptCharacter *mMovie;  // 0x10
    void *mHandle;         // 0x14: what the game's unload callback gets

    AptFile(const EAStringC &name);
    ~AptFile();

    AptCharacter *GetMainCharacter() const; // 0x39A578
    const EAStringC &GetName() const { return mName; }
    State GetState() const { return mState; }
    void *GetUserData() const { return mHandle; }
    void *GetAptData() const { return mData; }
    void setDataPointers(void *data, AptCharacter *movie, void *handle)
    {
        mData = data;
        mMovie = movie;
        mHandle = handle;
    }
    // The character a movie exports under a name, or 0. In AptAnimation.cpp.
    AptCharacter *FindExport(const char *name);
    // Whether file is one that this movie imports characters from. In AptLoad.cpp.
    bool isFileImported(AptSharedPtr<AptFile> file);
    void setState(State state) { mState = state; }

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x39A580
};

#ifndef APTFILE_DEFER_INLINES
inline AptCharacter *AptFile::GetMainCharacter() const
{
    return mMovie;
}
#endif

#endif
