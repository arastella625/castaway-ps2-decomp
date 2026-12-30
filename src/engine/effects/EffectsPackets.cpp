#include "engine/effects/EffectsManager.h"

namespace Effects {

// InitDrawPacket (0x3E9ED0) sits before this one. It is not written: its two branches start the same
// vector unit program (0x15E0) by two different labels, which one name per address can't express.

void InitParticlePackets(FastParticleEmitter *emitter)
{
    for (int i = 0; i < emitter->mPacketCount; i++) {
        FastParticlePacket *packet = emitter->mPackets[i];
        packet->mUnpackHeader = 0x6E018000;
        packet->mCycle = 0x60308001;
        packet->mUnpackParticles = 0x6C208041;
        packet->mUnpackExtra = 0x6F10C031;
        packet->mStartProgram = 0x17000000;
        packet->mNop[0] = 0;
        packet->mNop[1] = 0;
    }
}

}
