#ifndef APTMATH_H
#define APTMATH_H

#include "AptCharacterInst.h"

// Wii: AptMath, the clip rectangle stack. ClipStackPop is inlined on PS2; the pointer it returns
// is never used there, so only the count is touched.
class AptMath {
public:
    // One entry: a whole matrix and colour transform.
    struct ClipTransform_t {
        struct Colour {
            float mChannels[4];
        };
        float mMatrix[16]; // 0x00
        Colour mMul;       // 0x40
        Colour mAdd;       // 0x50
    };

    static void ClipStackMakeUnit();             // 0x39AC58
    static void ClipStackInit(unsigned int size); // 0x39AD70
    static void ClipStackShutdown();             // 0x39AE28
    static void ClipStackPushUnit(); // 0x39AD48
    static unsigned short m_nStackCount; // 0x49E81A
    static ClipTransform_t *m_pStackBase;       // 0x49E810
    static u8 *m_pAllocatedBase;          // 0x49E814
    static unsigned short m_nStackCapacity; // 0x49E818
    static ClipTransform_t *ClipStackGetTop() { return &m_pStackBase[m_nStackCount]; }
    static ClipTransform_t *ClipStackPush()
    {
        m_nStackCount++;
        return &m_pStackBase[m_nStackCount];
    }
    // Wii: a clip's matrix as four rows of four.
    static void MatConvert(ClipTransform_t *entry, const AptMatrix *matrix)
    {
        entry->mMatrix[0] = matrix->a;
        entry->mMatrix[1] = matrix->b;
        entry->mMatrix[2] = 0.0f;
        entry->mMatrix[3] = 0.0f;
        entry->mMatrix[4] = matrix->c;
        entry->mMatrix[5] = matrix->d;
        entry->mMatrix[6] = 0.0f;
        entry->mMatrix[7] = 0.0f;
        entry->mMatrix[8] = 0.0f;
        entry->mMatrix[9] = 0.0f;
        entry->mMatrix[10] = 1.0f;
        entry->mMatrix[11] = 0.0f;
        entry->mMatrix[12] = matrix->tx;
        entry->mMatrix[13] = matrix->ty;
        entry->mMatrix[14] = 0.0f;
        entry->mMatrix[15] = 1.0f;
    }
    // The parent's entry goes to vf4 to vf7, vf19 and vf20, and the child's becomes the product.
    // Names ours.
    static void ClipLoad(ClipTransform_t *entry)
    {
        __asm__ __volatile__("lqc2 $vf4,0(%0)\n\tlqc2 $vf5,16(%0)\n\tlqc2 $vf6,32(%0)\n\t"
                             "lqc2 $vf7,48(%0)\n\tlqc2 $vf19,64(%0)\n\tlqc2 $vf20,80(%0)"
                             : : "r"(entry));
    }
    static void ClipConcat(ClipTransform_t *entry)
    {
        __asm__ __volatile__(
            "lqc2 $vf8,0(%1)\n\tvmul.xyzw $vf19,$vf19,$vf8\n\tlqc2 $vf8,0(%0)\n\t"
            "vadd.xyzw $vf20,$vf20,$vf8\n\tlqc2 $vf8,0(%2)\n\tlqc2 $vf9,16(%2)\n\t"
            "lqc2 $vf11,48(%2)\n\tvmulax.xyzw ACC,$vf4,$vf8x\n\tvmaddy.xyzw $vf8,$vf5,$vf8y\n\t"
            "vmulax.xyzw ACC,$vf4,$vf9x\n\tsqc2 $vf19,64(%2)\n\tvmaddy.xyzw $vf9,$vf5,$vf9y\n\t"
            "vmulax.xyzw ACC,$vf4,$vf11x\n\tsqc2 $vf20,80(%2)\n\t"
            "vmadday.xyzw ACC,$vf5,$vf11y\n\tvmaddw.xyzw $vf11,$vf7,$vf11w\n\t"
            "vmove.xyzw $vf4,$vf8\n\tvmove.xyzw $vf5,$vf9\n\tvmove.xy $vf7,$vf11\n\t"
            "sqc2 $vf4,0(%2)\n\tsqc2 $vf5,16(%2)\n\tsqc2 $vf6,32(%2)\n\tsqc2 $vf7,48(%2)"
            : : "r"(&entry->mAdd), "r"(&entry->mMul), "r"(entry) : "memory");
    }
    static void *ClipStackPop()
    {
        m_nStackCount--;
        return &m_pStackBase[m_nStackCount];
    }
};

#endif
