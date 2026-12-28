#include "game/ECheats.h"
#include "common/StringFunctions.h"

ECheatLookup::ECheatLookup(int id, const char *name, CheatType type, void *value,
                           const char *description, bool a, bool b)
{
    mID = id;
    strncpy(mName, name, sizeof(mName));
    mName[sizeof(mName) - 1] = 0;
    mType = type;
    mValue = value;
    strlen(description);
    int length = strlen(description) + 1;
    if (length > 0x15e)
        mDescription = "";
    else
        mDescription = description;
    field_0x54 = b;
    field_0x58 = a;
    field_0x5c = 0;
}
