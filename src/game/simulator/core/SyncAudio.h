#ifndef GAME_SIMULATOR_CORE_SYNCAUDIO_H
#define GAME_SIMULATOR_CORE_SYNCAUDIO_H

#include "common/types.h"

// Wii: SyncAudio, the singleton behind the sync audio primitive (0x3B8 bytes on PS2).
class SyncAudio {
public:
    u8 pad_0x0[0x3b8];

    SyncAudio(); // 0x100100
    static SyncAudio *s_pInstance; // 0x491E80
    static SyncAudio *Instance()
    {
        if (!s_pInstance)
            s_pInstance = new SyncAudio();
        return s_pInstance;
    }
    long TrySyncAudio(s16 channel, int sample, s16 value, s16 &out); // 0x100B20
    int GetErrorCode(); // 0x1024E8
};

#endif
