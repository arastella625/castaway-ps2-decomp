#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EAudioStreamManager.h"
#include "engine/resource/ERAudioStream.h"

// The destructor is the key function, so the vtable is emitted here.
EAudioStreamManager::~EAudioStreamManager()
{
}

// A stream is not read here: the resource notes where it lies, and the file skips it. The
// second argument is the resource's size (as in EMovieMan).
EResource *EAudioStreamManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    u32 start = file->Tell();
    ERAudioStream *resource = new ERAudioStream(file, start, start + id - 1);
    resource->field_0x8 = flags;
    file->Seek(id, (EFile::SeekType)1);
    return resource;
}
