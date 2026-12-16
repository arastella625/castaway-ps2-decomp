#ifndef GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H
#define GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H

#include "common/types.h"

// Wii: AmbientScorePlayer, the music and background sounds of a scene. Only what CasScene
// uses is declared.
class AmbientScorePlayer {
public:
    u8 pad_0x0[0x38]; // CasScene::Init allocates 0x38 bytes

    AmbientScorePlayer();               // 0x244C98
    ~AmbientScorePlayer();              // 0x244D00
    void SetListenerCount(int count);   // 0x244D90
    void Load(const char *name);        // 0x1E67C0
    void Start();                       // 0x244E30
    void Stop();                        // 0x244E60
};

#endif
