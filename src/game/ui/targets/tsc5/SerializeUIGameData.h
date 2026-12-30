#ifndef GAME_UI_TARGETS_TSC5_SERIALIZEUIGAMEDATA_H
#define GAME_UI_TARGETS_TSC5_SERIALIZEUIGAMEDATA_H

#include "common/types.h"
#include "game/simulator/core/NghResFile.h"

// Wii: SerializeUIGameData, the memory the UI's part of a save goes through. PS2's
// SerializeUIData is empty.
class SerializeUIGameData {
public:
    static void AllocateLoadBuffers(); // 0x2E8478
    // Wii's names: what the save file calls for the UI's sections, "Uix1" to "Uix4". Save is empty.
    static void Save(NghResFile::SectionID section, NghResFile::SaveRecord &record);               // 0x343A10
    static void Load(NghResFile::SectionID section, const NghResFile::SaveRecord &record);         // 0x2E83E0
    static void SaveComplete(NghResFile::SectionID section, const NghResFile::SaveRecord &record); // 0x2E84F8
    void SerializeUIData();            // 0x2E8540

    static bool m_bInitialized;     // 0x499D54  Wii's name: registered with the save file
    static void *m_pLoadBuffers[4]; // 0x499D58, 0x400 bytes each
    static void *m_pSaveBuffer;     // 0x499D50  freed once the save is written. Name ours.
};

#endif
