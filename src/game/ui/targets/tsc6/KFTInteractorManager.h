#ifndef GAME_UI_TARGETS_TSC6_KFTINTERACTORMANAGER_H
#define GAME_UI_TARGETS_TSC6_KFTINTERACTORMANAGER_H

#include "common/types.h"

// Wii: KFTInteractorManager, the crafting screen's build mode, embedded in KFTTarget. 0x148
// bytes (Wii 0x15C): KFTTarget's FireMarshall follows it at +0x2EC. Only the functions called
// so far are declared.
class KFTInteractorManager {
public:
    u32 pad_0x0[0x52];

    void Initialize(); // 0x2FA470, creates its BBHTarget at +0x140 (Wii +0x154)
    void Update();     // 0x2FA558
};

#endif
