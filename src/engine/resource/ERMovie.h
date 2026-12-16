#ifndef ENGINE_RESOURCE_ERMOVIE_H
#define ENGINE_RESOURCE_ERMOVIE_H

#pragma interface

#include "engine/graphics/EMovie.h"
#include "game/level/EResource.h"

// Wii: ERMovie, a resource that plays a movie straight from its file. PS2 vtable 0x505080.
class ERMovie : public EResource {
public:
    EFile *mFile;    // 0x14
    u32 mStart;      // 0x18  where the movie begins in the file
    u32 mLength;     // 0x1C
    u32 mBufferSize; // 0x20  EMovieMan's, its word at 0xD38
    EMovie *mMovie;  // 0x24  0 when the player couldn't open the file

    ERMovie(EFile *file, u32 start, u32 size, u32 bufferSize); // 0x454B88
    virtual ~ERMovie();                                        // 0x454CA8

    void Start(int x, int y); // 0x454D50
    void Stop();              // 0x454D88
    void Update();            // 0x454DC8
    bool IsFinished();        // 0x454E00
};

#endif
