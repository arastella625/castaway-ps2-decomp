#include "base/core/EFile.h"
#include "base/core/SimsLightInfo.h"

void SimsLightInfo::Read(EFile *file)
{
    file->Read(&field_0x0, sizeof(field_0x0));
    file->Read(&field_0x2, sizeof(field_0x2));
    file->Read(&field_0x4, sizeof(field_0x4));
    file->Read(&field_0x8, sizeof(field_0x8));
    file->Read(&field_0x14, sizeof(field_0x14));
    file->Read(&field_0x18, sizeof(field_0x18));
}
