#ifndef GAME_LEVEL_EMITTER_H
#define GAME_LEVEL_EMITTER_H

#pragma interface

#include "common/types.h"
#include "engine/graphics/EInstance.h"

class EResource;

// What Emitter +0x80 points to (Wii +0x78): its resource is at +0x80 on both builds. The
// type is not known; the name is ours.
struct EmitterSource {
    u8 pad_0x0[0x80];
    EResource *mResource;    // 0x80
};

// Wii: Emitter, a particle emitter instance. PS2 vtables 0x4B2098 and 0x4B2050 (0x1970E0, the
// destructor, stores them). The first five slots are EInstance's own.
class Emitter : public EInstance {
public:
    EmitterSource *mSource;  // 0x80  Wii +0x78

    virtual ~Emitter();                              // 0x1970E0
    virtual int VisibilityTest(E3DWindow &window);
    virtual void Draw(ELevelDrawData &data);
    virtual const char *GetInstName(InstType &type); // 0x1971F0

    static void PEmitterSubmitParticlesCB(class ELevelDrawData &data,
                                          struct EOrderTableData *entry); // 0x197198
};

#endif
