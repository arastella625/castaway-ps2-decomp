#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "game/simulator/core2/TreeStack.h"

// Clear's body, which Read has inline twice. Name ours.
inline void EDataHeader::ClearInline()
{
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
    field_0xc = 0xFFFFFFFF;
    MainHeap()->Free(mName);
    mName = 0;
}

EDataHeader::EDataHeader()
{
    mName = 0;
    Clear();
}

EDataHeader::~EDataHeader()
{
    Clear();
}

void EDataHeader::Clear()
{
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
    field_0xc = 0xFFFFFFFF;
    MainHeap()->Free(mName);
    mName = 0;
}

char *EDataHeader::GetName()
{
    return mName;
}

// Four tries at a header with the right key and a version in the range; after the last one the
// file is back where it was.
bool EDataHeader::Read(EFile &file, u32 key, u32 minVersion, u32 maxVersion)
{
    int start = file.Tell();
    for (int tries = 0; tries < 4; tries++) {
        ClearInline();
        tries++;
        file.Seek(start, (EFile::SeekType)0);
        struct {
            u32 mVersion;
            u32 mKey;
            u32 field_0x8;
            u32 mNameLength;
        } header;
        file.Read(&header, sizeof(header));
        field_0x4 = header.mVersion;
        field_0x8 = header.mKey;
        field_0xc = header.field_0x8;
        u32 length = header.mNameLength;
        if (header.mKey != key) {
            char wanted[5];
            char found[5];
            int i;
            for (i = 0; i < 4; i++) {
                wanted[i] = ((char *)&key)[i];
                found[i] = ((char *)&field_0x8)[i];
            }
            wanted[i] = 0;
            found[i] = 0;
            if (tries < 4)
                continue;
            break;
        } else if (header.mVersion > maxVersion || header.mVersion < minVersion) {
            if (tries < 4)
                continue;
            break;
        } else {
            if (length == 0) {
                mName = 0;
            } else {
                mName = (char *)MainHeap()->MallocWrapper(length, 0);
                file.Read(mName, length);
            }
            file.Read(&field_0x10, 4);
            return true;
        }
    }
    ClearInline();
    file.Seek(start, (EFile::SeekType)0);
    return false;
}
