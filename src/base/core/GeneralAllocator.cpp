#include "base/core/GeneralAllocator.h"
#include "common/StringFunctions.h"

namespace EA {
namespace Allocator {

void GeneralAllocator::SetAllocatorName(const char *name)
{
    if (name) {
        strncpy(mName, name, sizeof(mName));
        mName[sizeof(mName) - 1] = 0;
    }
}

} // namespace Allocator
} // namespace EA
