#ifndef GAME_LEVEL_EMITTER_H
#define GAME_LEVEL_EMITTER_H

#include "common/types.h"
#include "engine/graphics/EInstance.h"

class EResource;

// What Emitter +0x80 points to (Wii +0x78): its resource is at +0x80 on both builds. The
// type is not known; the name is ours.
struct EmitterSource {
    u8 pad_0x0[0x80];
    EResource *mResource;    // 0x80
};

// Wii: Emitter, a particle emitter instance. Only what GetInstName reads is declared.
class Emitter {
public:
    u8 pad_0x0[0x80];
    EmitterSource *mSource;  // 0x80  Wii +0x78

    const char *GetInstName(EInstance::InstType &type); // 0x1971F0
};

#endif
