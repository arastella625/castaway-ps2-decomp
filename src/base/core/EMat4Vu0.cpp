#include "common/EVec3.h"
#include "common/EVec4.h"

// The EMat4 members that use the vector unit (VU0). Interrupts are off around each, since a
// handler could use the unit too.
extern "C" {
int DI();
int EI();
}

// Reads three floats from an address that needn't be aligned to 16 into VF8.
#define LOAD_VECTOR(reg)                                                                       \
    "lq $8,0(" reg ")\n\t"                                                                    \
    "lq $9,0x10(" reg ")\n\t"                                                                 \
    "mtsab " reg ",0\n\t"                                                                     \
    "qfsrv $10,$9,$8\n\t"                                                                     \
    "qmtc2 $10,$vf8\n\t"

void EMat4::PreScale(EMat4 &result, f32 scale) const
{
    DI();
    asm volatile("mfc1 $8,%2\n\t"
        "qmtc2 $8,$vf8\n\t"
        "lqc2 $vf4,0(%1)\n\t"
        "lqc2 $vf5,0x10(%1)\n\t"
        "lqc2 $vf6,0x20(%1)\n\t"
        "vmulx.xyz $vf4,$vf4,$vf8x\n\t"
        "vmulx.xyz $vf5,$vf5,$vf8x\n\t"
        "vmulx.xyz $vf6,$vf6,$vf8x\n\t"
        "sqc2 $vf4,0(%0)\n\t"
        "sqc2 $vf5,0x10(%0)\n\t"
        "sqc2 $vf6,0x20(%0)"
        : : "r"(this), "r"(&result), "f"(scale) : "$8");
    EI();
}

void EMat4::PreScale(EMat4 &result, const EVec3 &scale) const
{
    DI();
    asm volatile(LOAD_VECTOR("%2")
        "lqc2 $vf4,0(%1)\n\t"
        "lqc2 $vf5,0x10(%1)\n\t"
        "lqc2 $vf6,0x20(%1)\n\t"
        "vmulx.xyz $vf4,$vf4,$vf8x\n\t"
        "vmuly.xyz $vf5,$vf5,$vf8y\n\t"
        "vmulz.xyz $vf6,$vf6,$vf8z\n\t"
        "sqc2 $vf4,0(%0)\n\t"
        "sqc2 $vf5,0x10(%0)\n\t"
        "sqc2 $vf6,0x20(%0)"
        : : "r"(this), "r"(&result), "r"(&scale) : "$8", "$9", "$10");
    EI();
}

// Each row of a times b.
void EMat4::Mult4x4(const EMat4 &a, const EMat4 &b)
{
    DI();
    asm volatile("lqc2 $vf4,0(%2)\n\t"
        "lqc2 $vf5,0x10(%2)\n\t"
        "lqc2 $vf6,0x20(%2)\n\t"
        "lqc2 $vf7,0x30(%2)\n\t"
        "lqc2 $vf8,0(%1)\n\t"
        "vmulax.xyzw ACC,$vf4,$vf8x\n\t"
        "vmadday.xyzw ACC,$vf5,$vf8y\n\t"
        "vmaddaz.xyzw ACC,$vf6,$vf8z\n\t"
        "vmaddw.xyzw $vf9,$vf7,$vf8w\n\t"
        "lqc2 $vf10,0x10(%1)\n\t"
        "vmulax.xyzw ACC,$vf4,$vf10x\n\t"
        "vmadday.xyzw ACC,$vf5,$vf10y\n\t"
        "vmaddaz.xyzw ACC,$vf6,$vf10z\n\t"
        "vmaddw.xyzw $vf8,$vf7,$vf10w\n\t"
        "sqc2 $vf9,0(%0)\n\t"
        "lqc2 $vf11,0x20(%1)\n\t"
        "vmulax.xyzw ACC,$vf4,$vf11x\n\t"
        "vmadday.xyzw ACC,$vf5,$vf11y\n\t"
        "vmaddaz.xyzw ACC,$vf6,$vf11z\n\t"
        "vmaddw.xyzw $vf9,$vf7,$vf11w\n\t"
        "sqc2 $vf8,0x10(%0)\n\t"
        "lqc2 $vf10,0x30(%1)\n\t"
        "vmulax.xyzw ACC,$vf4,$vf10x\n\t"
        "vmadday.xyzw ACC,$vf5,$vf10y\n\t"
        "vmaddaz.xyzw ACC,$vf6,$vf10z\n\t"
        "vmaddw.xyzw $vf8,$vf7,$vf10w\n\t"
        "sqc2 $vf9,0x20(%0)\n\t"
        "sqc2 $vf8,0x30(%0)"
        : : "r"(this), "r"(&a), "r"(&b));
    EI();
}

EMat4 &EMat4::PreTranslate(const EVec3 &offset)
{
    DI();
    asm volatile(LOAD_VECTOR("%1")
        "lqc2 $vf4,0(%0)\n\t"
        "lqc2 $vf5,0x10(%0)\n\t"
        "lqc2 $vf6,0x20(%0)\n\t"
        "lqc2 $vf7,0x30(%0)\n\t"
        "vmulax.xyz ACC,$vf4,$vf8x\n\t"
        "vmadday.xyz ACC,$vf5,$vf8y\n\t"
        "vmaddz.xyz $vf9,$vf6,$vf8z\n\t"
        "vadd.xyz $vf7,$vf7,$vf9\n\t"
        "sqc2 $vf7,0x30(%0)"
        : : "r"(this), "r"(&offset) : "$8", "$9", "$10");
    EI();
    return *this;
}

EMat4 &EMat4::PreScaleOutOfLine(const EVec3 &scale)
{
    PreScale(*this, scale);
    return *this;
}

// The rows of a matrix weighted by a vector. The Wii has an operator* here; the PS2 function
// returns nothing, so the name is ours.
void Transform(EVec4 &result, const EMat4 &matrix, const EVec4 &v)
{
    DI();
    asm volatile("lqc2 $vf4,0(%1)\n\t"
        "lqc2 $vf5,0x10(%1)\n\t"
        "lqc2 $vf6,0x20(%1)\n\t"
        "lqc2 $vf7,0x30(%1)\n\t"
        "lqc2 $vf8,0(%2)\n\t"
        "vmulax.xyzw ACC,$vf4,$vf8x\n\t"
        "vmadday.xyzw ACC,$vf5,$vf8y\n\t"
        "vmaddaz.xyzw ACC,$vf6,$vf8z\n\t"
        "vmaddw.xyzw $vf9,$vf7,$vf8w\n\t"
        "sqc2 $vf9,0(%0)"
        : : "r"(&result), "r"(&matrix), "r"(&v));
    EI();
}
