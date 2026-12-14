#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EFontManager.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EFontManager::~EFontManager()
{
}

EResource *EFontManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERFont *resource = new ERFont;
    resource->field_0x8 = flags;
    resource->Load(*file);
    return resource;
}
