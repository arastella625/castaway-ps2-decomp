#include "Apt.h"

void AptMath::ClipStackMakeUnit()
{
    ClipTransform_t::Colour mul = {{1.0f, 1.0f, 1.0f, 1.0f}};
    ClipTransform_t::Colour add = {{0.0f, 0.0f, 0.0f, 0.0f}};
    ClipTransform_t *entry = &m_pStackBase[m_nStackCount];
    entry->mMatrix[0] = 1.0f;
    entry->mMatrix[1] = 0.0f;
    entry->mMatrix[2] = 0.0f;
    entry->mMatrix[3] = 0.0f;
    entry->mMatrix[4] = 0.0f;
    entry->mMatrix[5] = 1.0f;
    entry->mMatrix[6] = 0.0f;
    entry->mMatrix[7] = 0.0f;
    entry->mMatrix[8] = 0.0f;
    entry->mMatrix[9] = 0.0f;
    entry->mMatrix[10] = 1.0f;
    entry->mMatrix[11] = 0.0f;
    entry->mMatrix[12] = 0.0f;
    entry->mMatrix[13] = 0.0f;
    entry->mMatrix[14] = 0.0f;
    entry->mMatrix[15] = 1.0f;
    entry->mMul = mul;
    entry->mAdd = add;
}

void AptMath::ClipStackPushUnit()
{
    m_nStackCount++;
    ClipStackMakeUnit();
}

void AptMath::ClipStackInit(unsigned int size)
{
    if ((int)(gAptOptFlags & 1)) {
        // One statement: as two, the stores swap.
        m_pAllocatedBase = (u8 *)(m_pStackBase = (ClipTransform_t *)0x70002000);
    } else {
        m_pAllocatedBase = (u8 *)gpNonGCPoolManager->Allocate(size * sizeof(ClipTransform_t) + 0x10);
        u8 *base = m_pAllocatedBase;
        if ((unsigned int)base & 0xF)
            base = (u8 *)((unsigned int)(base + 0x10) & 0xFFFFFFF0);
        m_pStackBase = (ClipTransform_t *)base;
    }
    m_nStackCapacity = size;
    m_nStackCount = 0;
    ClipStackMakeUnit();
}

void AptMath::ClipStackShutdown()
{
    if (m_pStackBase) {
        if (!(bool)(gAptOptFlags & 1))
            gpNonGCPoolManager->Deallocate(m_pAllocatedBase, m_nStackCapacity * sizeof(ClipTransform_t) + 0x10);
    }
    m_pStackBase = 0;
}
