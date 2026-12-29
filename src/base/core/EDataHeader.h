#ifndef BASE_CORE_EDATAHEADER_H
#define BASE_CORE_EDATAHEADER_H

#include "common/types.h"

class EFile;

// Wii: EDataHeader, the header a resource file starts with (ERTexture::Load reads one).
// Fields from the Wii Clear; no vptr, so the offsets are the Wii's.
class EDataHeader {
public:
    char *mName;     // 0x00  heap-allocated; Clear frees it
    u32 field_0x4;   // 0x04  the file's version (ERShader::DoLoad)
    int field_0x8;   // 0x08
    u32 field_0xc;   // 0x0C  Clear sets all bits
    u32 field_0x10;  // 0x10  ERTexture::Load keeps its low 24 bits

    EDataHeader();
    ~EDataHeader();
    void Clear();
    inline void ClearInline();
    char *GetName();
    bool Read(EFile &file, u32 key, u32 minVersion, u32 maxVersion); // 0x3C5DA8
};

#endif
