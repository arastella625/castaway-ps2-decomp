#ifndef ENGINE_GRAPHICS_EMOVIE_H
#define ENGINE_GRAPHICS_EMOVIE_H

#pragma interface

#include "common/types.h"

class EFile;

// Wii: EMovie, a movie player, made by EGraphics::CreateMovie. The vptr is at 8. The slots are
// the ones ERMovie's functions of the same names call; slot 4 is a placeholder.
class EMovie {
public:
    u8 pad_0x0[0x8];
    // vptr           0x08

    virtual bool Open(EFile *file, u32 start, u32 size, u32 bufferSize);
    virtual void Start(int x, int y);
    virtual void Stop();
    virtual void Slot4();
    virtual bool IsFinished();
    virtual void Update();
};

#endif
