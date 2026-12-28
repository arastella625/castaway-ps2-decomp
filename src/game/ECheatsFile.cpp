#include "game/ECheats.h"
#include "base/core/EFileSystem.h"
#include "common/StringFunctions.h"
#include "engine/graphics/EGraphics.h"
#include "engine/resource/EResourceLoader.h"

extern "C" const char _ctype_[]; // 0x509428

// The C library's isgraph.
static inline int IsGraph(char c)
{
    return (_ctype_ + 1)[c] & 0x17;
}

// Wii's name; there it only sets the flag. Reads "name = value" lines from the disc's SYSTEM.CNF
// into the cheats' fields, one line at a time; '#' starts a comment. A file for another
// version ends the reading.
void ECheats::ReadCheatsFile()
{
    EFile *file;
    field_0x104 = 1;
    if (!_eorFileSys.Create(file, "SYSTEM.CNF", "rb", EFile::DeviceType_Any, EFile::AccessMode_Any, 0))
        return;
    char *buffer = (char *)MainHeap()->MallocWrapper(file->field_0x14 + 1, 0);
    if (!buffer) {
        _eorFileSys.Destroy(file);
        return;
    }
    bool wrongVersion = false;
    char *text = buffer;
    memset(buffer, 0, file->field_0x14 + 1);
    file->Read(buffer, file->field_0x14);
    _eorFileSys.Destroy(file);

    HashIterator it;
    while (*text) {
        char line[0x100];
        line[0] = 0;
        char *out = line;
        while (*text && *text != '\n')
            *out++ = *text++;
        if (*text)
            *out++ = *text++;
        *out = 0;
        if (line[0] == '#')
            continue;

        char name[0x40];
        char value[0x40];
        int i = 0;
        name[0] = 0;
        value[0] = 0;
        int count = 0;
        while (IsGraph(line[i]) && line[i] != '=' && count < 0x40) {
            name[count] = line[i];
            i++;
            count++;
        }
        name[count] = 0;
        while (line[i] && (!IsGraph(line[i]) || line[i] == '='))
            i++;
        count = 0;
        while (IsGraph(line[i]) && count < 0x40) {
            value[count] = line[i];
            i++;
            count++;
        }
        value[count] = 0;

        it = find(name);
        if (it != end()) {
            ECheatLookup *cheat = it.mNode;
            switch (cheat->mType) {
            case 2: {
                bool *field = (bool *)cheat->mValue;
                *field = AtoI(value) != 0;
                break;
            }
            case 8: {
                f32 *field = (f32 *)cheat->mValue;
                *field = AtoF(value);
                break;
            }
            case 3:
            case 4:
            case 5: {
                u8 *field = (u8 *)cheat->mValue;
                *field = AtoI(value);
                break;
            }
            case 6: {
                s16 *field = (s16 *)cheat->mValue;
                *field = AtoI(value);
                break;
            }
            case 1: {
                f32 version = 0.0f;
                f32 fileVersion = 0.0f;
                f32 scanned;
                if (stricmp(name, "VER") == 0) {
                    if (Sscanf("1.00", "%f", &scanned) == 1)
                        version = scanned;
                    if (Sscanf(value, "%f", &scanned) == 1)
                        fileVersion = scanned;
                    if (version != fileVersion)
                        wrongVersion = true;
                    else
                        strcpy((char *)cheat->mValue, value);
                } else {
                    if (Sscanf("1.05", "%f", &scanned) == 1)
                        version = scanned;
                    if (Sscanf(value, "%f", &scanned) == 1)
                        fileVersion = scanned;
                    if (fileVersion < version)
                        wrongVersion = true;
                    else
                        strcpy((char *)cheat->mValue, value);
                }
                break;
            }
            case 7:
                strcpy((char *)cheat->mValue, value);
                break;
            }
            if (wrongVersion)
                break;
        }
    }
    _pResLoader->EnableReloads(false);
    _pGfx->field_0x2a8 = 0;
    MainHeap()->Free(buffer);
}
