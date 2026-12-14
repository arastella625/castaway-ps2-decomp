#include "engine/core/EEngine.h"

// The PS2 engine's ring getters. They sit in another unity file from EEngine's, with their
// own copies of the ring names.

void EPS2Engine::GetDMARingMemoryUseInfo(HeapUseInfo *info)
{
    info->mHeapId = 0x14;
    info->mName = "DMA Ring";
    info->mUsed = gDMARingSize >> 10;
    info->field_0x8 = (gDMARingSize - gDMARingStat0) >> 10;
    info->field_0xc = (gDMARingSize >> 10) - (gDMARingStat1 >> 10);
    info->field_0x10 = (gDMARingStat1 + 0x3FF) >> 10;
    info->field_0x14 = gDMARingStat2;
    info->field_0x18 = 0;
}

void EPS2Engine::GetDMARingHeapInfo(HeapInfo *info)
{
    info->mName = "DMA Ring";
    info->field_0x24 = 1;
    info->mHeapId = 0x14;
    u32 size = gDMARingSize >> 10;
    u32 start = mDMARingBase;
    info->mStart = start;
    info->mEnd = start + size;
}

void EPS2Engine::GetTextureRingMemoryUseInfo(HeapUseInfo *info)
{
    info->mHeapId = 0x15;
    info->mName = "Texture Ring";
    info->mUsed = gTextureRingSize >> 10;
    info->field_0x8 = (gTextureRingSize - gTextureRingStat0) >> 10;
    info->field_0xc = (gTextureRingSize >> 10) - (gTextureRingStat1 >> 10);
    info->field_0x10 = (gTextureRingStat1 + 0x3FF) >> 10;
    info->field_0x14 = gTextureRingStat2;
    info->field_0x18 = 0;
}

void EPS2Engine::GetTextureRingHeapInfo(HeapInfo *info)
{
    info->mName = "Texture Ring";
    info->field_0x24 = 1;
    info->mHeapId = 0x15;
    u32 size = gTextureRingSize >> 10;
    u32 start = mTextureRingBase;
    info->mStart = start;
    info->mEnd = start + size;
}
