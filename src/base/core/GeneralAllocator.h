#ifndef BASE_CORE_GENERALALLOCATOR_H
#define BASE_CORE_GENERALALLOCATOR_H

#include "common/types.h"

namespace EA {
namespace Allocator {

// Wii: EA::Allocator::GeneralAllocator, EA's heap. Only the name is placed: PS2 keeps it at
// 0x4F8 (Wii 0x4E5).
class GeneralAllocator {
public:
    u8 pad_0x0[0x4F8];
    char mName[0x40]; // 0x4F8

    void SetAllocatorName(const char *name);
};

} // namespace Allocator
} // namespace EA

#endif
