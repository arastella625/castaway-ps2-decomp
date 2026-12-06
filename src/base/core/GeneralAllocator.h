#ifndef BASE_CORE_GENERALALLOCATOR_H
#define BASE_CORE_GENERALALLOCATOR_H

#include "common/types.h"

namespace EA {
namespace Allocator {

// Wii: EA::Allocator::GeneralAllocator, EA's heap. Only the name and the option bits are
// placed: PS2 keeps the name at 0x4F8 (Wii 0x4E5).
class GeneralAllocator {
public:
    typedef u32 (*CoreFreeFunction)(GeneralAllocator *allocator, void *core, u32 size, void *context);

    u32 field_0x0;
    unsigned int mFastBinsEnabled : 1; // 0x4, bit 0: Wii Compact tests it before ClearFastBins
    unsigned int mFlags : 31;
    u8 pad_0x8[0x4F0];
    char mName[0x40]; // 0x4F8

    GeneralAllocator(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
                     CoreFreeFunction coreFree, void *context); // 0x3C0A60
    bool Init(void *core, u32 size, bool shouldFreeCore, bool shouldTrimCore,
              CoreFreeFunction coreFree, void *context);        // 0x3C0C50
    void SetOption(int option, int value);                       // 0x3C10B8
    void ClearFastBins();                                        // 0x3C2AA0
    void *Malloc(u32 size, int flags);                           // 0x3D8718
    void *MallocAligned(u32 size, u32 alignment, u32 offset, int flags); // 0x3D87F0
    void *Calloc(u32 count, u32 size, int flags);                // 0x3D8890
    void Free(void *block);                                      // 0x3D8790
    void SetAllocatorName(const char *name);
};

} // namespace Allocator
} // namespace EA

#endif
