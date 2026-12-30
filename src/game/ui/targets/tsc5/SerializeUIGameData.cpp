#include "game/ui/targets/tsc5/SerializeUIGameData.h"
#include "base/core/engine/dependencies/EAHeap.h"

void SerializeUIGameData::Save(NghResFile::SectionID section, NghResFile::SaveRecord &record)
{
}

void SerializeUIGameData::Load(NghResFile::SectionID section, const NghResFile::SaveRecord &record)
{
    bool known = true;
    int index = 0;
    if (section == 0x55697831)
        index = 0;
    else if (section == 0x55697832)
        index = 1;
    else if (section == 0x55697833)
        index = 2;
    else if (section == 0x55697834)
        index = 3;
    else
        known = false;
    if (known) {
        u32 size = record.mSize;
        if (size > 0x400)
            size = 0x400;
        memcpy(m_pLoadBuffers[index], record.mData, size);
    }
}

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

void SerializeUIGameData::SaveComplete(NghResFile::SectionID section, const NghResFile::SaveRecord &record)
{
    if (m_pSaveBuffer) {
        MainHeap()->Free(m_pSaveBuffer);
        m_pSaveBuffer = 0;
    }
}

void SerializeUIGameData::SerializeUIData()
{
}
