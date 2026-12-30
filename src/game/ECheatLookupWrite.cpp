#include "base/core/EFile.h"
#include "common/StringFunctions.h"
#include "game/ECheats.h"

// One line of the cheat file: the name and value, then the description as a comment.
void ECheatLookup::WriteCheat(EFile *file, int &count)
{
    char line[0x100];
    int length;
    line[0] = 0;
    switch (mType) {
    case 2:
        Sprintf(line, "%s = %d", mName, *(int *)mValue);
        break;
    case 3:
        Sprintf(line, "%s = %d", mName, *(u8 *)mValue);
        break;
    case 8:
        ((int (*)(char *, const char *, const char *, f32))Sprintf)(line, "%s = %f", mName, *(f32 *)mValue);
        break;
    case 4:
    case 5:
        Sprintf(line, "%s = %d", mName, *(s8 *)mValue);
        break;
    case 6:
        Sprintf(line, "%s = %d", mName, *(s16 *)mValue);
        break;
    case 1:
    case 7:
        Sprintf(line, "%s = %s", mName, (char *)mValue);
        break;
    }
    if (mDescription && *mDescription) {
        length = strlen(line);
        int tabs = (0x33 - length) >> 2;
        if (tabs == 0)
            tabs = 1;
        if (tabs > 0) {
            int i;
            for (i = 0; i < tabs; i++)
                line[length + i] = '\t';
            line[length + i] = 0;
        }
        strcat(line, "// ");
        strcat(line, mDescription);
    }
    strcat(line, "\r\n");
    length = strlen(line);
    if (length)
        file->Write(line, length);
    if (field_0x58) {
        Sprintf(line, "\r\n");
        length = strlen(line);
        file->Write(line, length);
        count = 0;
    }
}
