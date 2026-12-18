#include "engine/manager/EResourceManagerInline.h"
#include "base/core/EFile.h"
#include "engine/manager/EMovieMan.h"
#include "engine/resource/ERMovie.h"

// The destructor is the key function, so the vtable is emitted here.
EMovieMan::~EMovieMan()
{
}

// The player may have read some of the file, so the skip counts from where it is now. The
// second argument is the resource's size.
EResource *EMovieMan::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    int start = file->Tell();
    ERMovie *resource = new ERMovie(file, start, id, mBufferSize);
    resource->field_0x8 = flags;
    int left = id - (file->Tell() - start);
    file->Seek(left, (EFile::SeekType)1);
    return resource;
}
