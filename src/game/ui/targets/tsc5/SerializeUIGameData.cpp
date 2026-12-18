#include "game/ui/targets/tsc5/SerializeUIGameData.h"
#include "base/core/engine/dependencies/EAHeap.h"

void SerializeUIGameData::AllocateLoadBuffers()
{
    for (int i = 0; i < 4; i++) {
        if (m_pLoadBuffers[i]) {
            MainHeap()->Free(m_pLoadBuffers[i]);
            m_pLoadBuffers[i] = 0;
        }
        m_pLoadBuffers[i] = MainHeap()->MallocWrapper(0x400, 0);
    }
}

void SerializeUIGameData::SaveComplete()
{
    if (m_pSaveBuffer) {
        MainHeap()->Free(m_pSaveBuffer);
        m_pSaveBuffer = 0;
    }
}

void SerializeUIGameData::SerializeUIData()
{
}
