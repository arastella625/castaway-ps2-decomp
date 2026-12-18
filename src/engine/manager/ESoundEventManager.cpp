#include "engine/manager/ESoundEventManager.h"
#include "engine/resource/ERSoundEvent.h"
#include "base/core/engine/dependencies/EAHeap.h"

// EResourceManager.cpp and ERSoundEvent.cpp keep the out-of-line copies.
inline void *EResourceManager::Alloc(unsigned long size, unsigned int alignment)
{
    return GetHeap()->MallocAlignedWrapper(size, alignment, 0, GetAllocationFlags());
}

inline void *ERSoundEvent::operator new(unsigned int size)
{
    return g_soundeventman.Alloc(size, 8);
}

EResource *ESoundEventManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERSoundEvent *event = new ERSoundEvent;
    event->field_0x8 = flags;
    event->Load(file);
    return event;
}
