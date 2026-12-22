#ifndef APTFILE_H
#define APTFILE_H

#include "AptValueGCAllocator.h"
#include "EAStringC.h"

class AptCharacter;

// Wii: AptFile, a movie file, 0x18 bytes, counted by AptSharedPtr.
class AptFile {
public:
    enum State {
        State_3 = 3, // 3 to 5: the movie's data is in memory and its pointers are resolved
        State_4,     // AptUpdateZombieVector's, for a movie whose clip has gone
        State_5
    };

    int mRefCount;         // 0x00: AptSharedPtrIncRef counts it
    EAStringC mName;       // 0x04
    State mState;          // 0x08
    void *mData;           // 0x0C: the file as loaded
    AptCharacter *mMovie;  // 0x10
    void *mHandle;         // 0x14: what the game's unload callback gets

    ~AptFile();

    AptCharacter *GetMainCharacter() const { return mMovie; }
    const EAStringC &GetName() const { return mName; }
    void setState(State state) { mState = state; }

    static void operator delete(void *block, unsigned int size); // 0x39A580
};

#endif
