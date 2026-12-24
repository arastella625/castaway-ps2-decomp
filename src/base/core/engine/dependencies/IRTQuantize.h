#ifndef BASE_CORE_ENGINE_DEPENDENCIES_IRTQUANTIZE_H
#define BASE_CORE_ENGINE_DEPENDENCIES_IRTQUANTIZE_H

#include "common/types.h"

// Wii: IRTQuantize, the interface of the colour quantizers (ERTQuantize for RGB, ERTQuantize4D
// for RGBA). Its Wii vtable has 8 slots, all pure. On PS2 the derived class's vptr is at 0 (GCC
// 2.95 puts a class's own vptr after its fields, so this one comes from a base) and its
// destructor is the last slot, after Deallocate: the base declares the seven below and no
// virtual destructor of its own here.
class IRTQuantize {
public:
    virtual bool Init(u32 a, u32 b, void *(*alloc)(u32), void (*free)(void *), bool c) = 0;
    virtual void AddPixel(u8 *pixel) = 0;
    virtual void Compute() = 0;
    virtual int GetPaletteSize() = 0;
    virtual void GetPaletteEntry(int index, u8 *pixel) = 0;
    virtual int GetClosestColor(u8 *pixel) = 0;
    virtual void Deallocate() = 0;
};

#endif
