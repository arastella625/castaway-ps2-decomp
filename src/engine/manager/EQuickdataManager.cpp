#include "engine/manager/EResourceManagerInline.h"
#include "base/core/EFile.h"
#include "common/ERQuickdata.h"

// The destructor is the key function, so the vtable is emitted here.
EQuickdataManager::~EQuickdataManager()
{
}

bool EQuickdataManager::CanCache(EResource *resource)
{
    return true;
}

EAHeap *EQuickdataManager::GetHeap()
{
    return ResourceHeap();
}

// A resource holds every language's tables; loading keeps the current one's, so the file is
// moved to the end of the resource afterwards. The second argument is the resource's size.
EResource *EQuickdataManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERQuickdata *resource = new ERQuickdata;
    resource->field_0x8 = flags;
    int start = file->Tell();
    resource->Load(file, mLanguage);
    file->Seek(start + id, (EFile::SeekType)0);
    return resource;
}
