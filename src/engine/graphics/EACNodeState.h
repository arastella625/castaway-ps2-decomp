#ifndef ENGINE_GRAPHICS_EACNODESTATE_H
#define ENGINE_GRAPHICS_EACNODESTATE_H

#include "base/core/EQuat.h"

// Three numbers from 0 to 1 in sixteen bits each. Packed: the inlined members store a byte at a
// time. Name ours.
struct EVec3Packed {
    u16 x, y, z;

    EVec3Packed()
    {
        x = 0;
        y = 0;
        z = 0;
    }
    // A function: 1.0 leaves 0xFFFF for the high byte, where the plain expression leaves -1.
    static u16 Pack(f32 v) { return v * 65535.0f; }
    void Set(f32 v) { x = y = z = Pack(v); }
    void Set(f32 x_, f32 y_, f32 z_)
    {
        x = x_ * 65535.0f;
        y = y_ * 65535.0f;
        z = z_ * 65535.0f;
    }
    void Set(const EVec3 &v)
    {
        x = Pack(v.x);
        y = Pack(v.y);
        z = Pack(v.z);
    }
} __attribute__((packed));

// Wii: EACNodeState, the pose of one node before it becomes a matrix. Field names ours.
struct EACNodeState {
    EQuat mRotation;  // 0x00
    EVec3 mPosition;  // 0x10
    EVec3 mScale;     // 0x1c
    EVec3Packed field_0x28; // 0x28  the next four come from AnimateSpecial
    f32 field_0x30;   // 0x30
    f32 field_0x34;   // 0x34
    f32 field_0x38;   // 0x38
    u32 mFlags;       // 0x3c  1 moved, 2 scaled, 4 scaled unevenly, 8 hidden, 0x20 to 0x100 which of
                      //       the four above are set

    // Assembly in the original too: every copy goes through t0 to t3, even where v0 and v1 are
    // free, and the compiler's own copy of 64 bytes loads and stores one quadword at a time.
    EACNodeState &operator=(const EACNodeState &other)
    {
        __asm__ __volatile__("lq $8,0(%1)\n\tlq $9,16(%1)\n\tlq $10,32(%1)\n\tlq $11,48(%1)\n\t"
                             "sq $8,0(%0)\n\tsq $9,16(%0)\n\tsq $10,32(%0)\n\tsq $11,48(%0)"
                             :
                             : "r"(this), "r"(&other)
                             : "$8", "$9", "$10", "$11", "memory");
        return *this;
    }

    // The pose that changes nothing. Name ours.
    void Init()
    {
        mFlags = 0;
        mRotation.x = mRotation.y = mRotation.z = 0.0f;
        mRotation.w = 1.0f;
        mPosition = EVec3(0.0f);
        mScale = EVec3(1.0f);
        field_0x28.Set(1.0f);
        field_0x30 = 1.0f;
        field_0x34 = 10.0f;
        field_0x38 = 0.0f;
    }
} __attribute__((aligned(16)));
STATIC_ASSERT(EACNodeState_size, sizeof(EACNodeState) == 0x40);

#endif
