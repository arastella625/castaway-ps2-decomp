#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EAmbientScoreManager.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EAudioSampleManager.h"
#include "engine/manager/EFlashManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/ESoundEventManager.h"
#include "engine/manager/ETextureManager.h"
#include "engine/graphics/EGraphics.h"

// Wii: the heaps' out-of-memory callbacks (engine/manager). Each frees unreferenced resources
// of the managers that use the heap, and returns true when the allocation is worth retrying.

extern EAmbientScoreManager g_ambientscoreman; // 0x584828

// engine/manager/EResourceManager.cpp keeps the out-of-line copy; the callbacks inline it.
inline int EResourceManager::MakeSpace()
{
    if (mFree.GetUnreferencedResourceCount())
        return mFree.MakeSpace(3);
    return 0;
}

// Our name. Frees until three times the size is gone or nothing more can go.
static inline bool FreeUnreferenced(EResourceManager &manager, u32 size)
{
    if (manager.mFree.GetUnreferencedResourceCount()) {
        u32 wanted = size * 3;
        u32 total = 0;
        int freed;
        do {
            freed = manager.MakeSpace();
            total += freed;
        } while (freed && total < wanted);
        return true;
    }
    return false;
}

bool AudioHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                         void *context)
{
    u32 total = 0;
    int freed;
    do {
        freed = g_soundeventman.MakeSpace();
        freed += ((EAudioSampleManager *)_pAudiosampleman)->MakeSpace();
        freed += g_ambientscoreman.MakeSpace();
        total += freed;
    } while (freed && total < size);
    return total != 0;
}

bool ShaderHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                          void *context)
{
    return FreeUnreferenced(_shaderman, size);
}

bool TextureHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                           void *context)
{
    if (FreeUnreferenced(_textureman, size)) {
        _pGfx->Flush();
        return true;
    }
    return false;
}

bool AnimationHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                             void *context)
{
    return FreeUnreferenced(_animman, size);
}

bool ModelHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                         void *context)
{
    if (FreeUnreferenced(_modelman, size)) {
        _pGfx->Flush();
        return true;
    }
    return false;
}

bool FlashesHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                           void *context)
{
    return FreeUnreferenced(_flashman, size);
}

bool AptHeapFreeMemory(EA::Allocator::GeneralAllocator *heap, unsigned int size, unsigned int alignment,
                       void *context)
{
    return FreeUnreferenced(_flashman, size);
}
