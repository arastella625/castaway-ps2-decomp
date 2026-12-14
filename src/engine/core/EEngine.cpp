#include "engine/core/EEngine.h"

// The PS2 build reports no use for its two rings and the system heap: every count is 0.

void EEngine::GetDMARingMemoryUseInfo(HeapUseInfo *info)
{
    info->mName = "DMA Ring";
    info->mHeapId = 0x14;
    info->mUsed = 0;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetDMARingHeapInfo(HeapInfo *info)
{
    info->mName = "DMA Ring";
    info->field_0x24 = 0;
    info->mHeapId = 0x14;
}

void EEngine::GetTextureRingMemoryUseInfo(HeapUseInfo *info)
{
    info->mName = "Texture Ring";
    info->mHeapId = 0x15;
    info->mUsed = 0;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetTextureRingHeapInfo(HeapInfo *info)
{
    info->mName = "Texture Ring";
    info->field_0x24 = 0;
    info->mHeapId = 0x15;
}

void EEngine::GetMemoryUseSystemInfo(HeapUseInfo *info)
{
    info->mName = "System Heap";
    info->mHeapId = 0x17;
    info->mUsed = 1;
    info->field_0x8 = 0;
    info->field_0xc = 0;
    info->field_0x10 = 0;
    info->field_0x14 = 0;
    info->field_0x18 = 0;
}

void EEngine::GetSystemHeapInfo(HeapInfo *info)
{
    info->mName = "System Heap";
    info->field_0x24 = 0;
    info->mHeapId = 0x17;
}
