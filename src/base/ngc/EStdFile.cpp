#include "base/core/EFile.h"
#include "base/core/EFileSystem.h"

// Wii: the engine's C file layer (base/ngc), a stdio look-alike over EFile for code that wants
// FILE-style calls (CTGFileImpl). An EFILE is an EFile. game/misc/CTGFileImpl.h declares the
// ones it calls; efclose returns 0 here, which that header's void hides. efseek (0x3E1CF0)
// maps whence through a function-local table (Wii: lutSeekType), so it is left for now.
struct EFILE;

extern "C" {

// Any device and any access, as TGAWriter's own opens use.
EFILE *efopen(const char *name, const char *mode)
{
    EFile *file = 0;
    _eorFileSys.Create(file, name, mode, EFile::DeviceType_Any, EFile::AccessMode_Any, 0);
    return (EFILE *)file;
}

int efclose(EFILE *file)
{
    EFile *f = (EFile *)file;
    _eorFileSys.Destroy(f);
    return 0;
}

int efread(void *buffer, int size, int count, EFILE *file)
{
    return ((EFile *)file)->Read(buffer, size * count);
}

long eftell(EFILE *file)
{
    return (u32)((EFile *)file)->Tell();
}
}
