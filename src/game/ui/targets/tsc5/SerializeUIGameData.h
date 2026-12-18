#ifndef GAME_UI_TARGETS_TSC5_SERIALIZEUIGAMEDATA_H
#define GAME_UI_TARGETS_TSC5_SERIALIZEUIGAMEDATA_H

#include "common/types.h"

// Wii: SerializeUIGameData, the memory the UI's part of a save goes through. PS2's
// SerializeUIData is empty.
class SerializeUIGameData {
public:
    static void AllocateLoadBuffers(); // 0x2E8478
    static void SaveComplete();        // 0x2E84F8
    void SerializeUIData();            // 0x2E8540

    static void *m_pLoadBuffers[4]; // 0x499D58, 0x400 bytes each
    static void *m_pSaveBuffer;     // 0x499D50  freed once the save is written. Name ours.
};

#endif
