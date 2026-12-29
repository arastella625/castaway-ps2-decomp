#include "game/UIDB.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EGlobal.h"

extern "C" int strcmp(const char *a, const char *b);
// Wii: ewcslen__FPCUs (base/core).

int UIDB::UIDBGetInt(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_INT);
    if (record)
        return record->mInt;
    return 0;
}

u16 *UIDB::UIDBGetString(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record)
        return record->mString;
    return 0;
}

int UIDB::UIDBSetInt(const char *name, int value)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_INT);
    if (record) {
        record->mInt = value;
        return 1;
    }
    return 0;
}

static const u16 sEmpty[] = { 0 };

int UIDB::UIDBSetString(const char *name, const u16 *text)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record) {
        int length = ewcslen(text);
        if (length >= 0x40)
            length = 0x3f;
        ewcsncpy(record->mString, text, length);
        ewcscpy(record->mString + length, sEmpty);
        return 1;
    }
    return 0;
}

UIDBData *UIDB::UIDBFindRecord(const char *name, UIDBData::eUIDBDataType type)
{
    UIDBData *record;
    bool found = false;
    int i = 0;
    do {
        record = &s_UIDBTable[i];
        if (record->mType == type && strcmp(record->mName, name) == 0)
            found = true;
    } while (!found && ++i < 49);
    if (found)
        return record;
    return 0;
}

// Frees every string's characters.
void UIDB::UIDBShutdown()
{
    for (int i = 0; i < 49; i++) {
        UIDBData *record = &s_UIDBTable[i];
        if (record->mType == UIDBData::UIDB_STRING) {
            if (record->mString) {
                MainHeap()->Free(record->mString);
                record->mString = 0;
            }
            record->mType = (UIDBData::eUIDBDataType)0;
        }
    }
    s_UIDBInitialized = false;
}
