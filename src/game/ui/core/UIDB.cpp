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

#ifdef NON_MATCHING
// One word short: the game puts `move v0, zero` in the delay slot of the found test, so the
// exit path's movn starts from 0; this build leaves the slot empty, and the verifier counts
// 16 of 39 words after the shift. PS2 walks the table with a pointer where Wii counts to 49.
// Tried: a pointer do-while (37 off), an index for loop with a break (25), the loop and the
// pointer as two variables (19), `i < 49 && !found` (7, the tests swapped), and with
// `!found && i < 49`: a ternary, a result local and an early return 0 at the end, an int
// flag, nested ifs and a while loop, all 16.
UIDBData *UIDB::UIDBFindRecord(const char *name, UIDBData::eUIDBDataType type)
{
    UIDBData *record;
    bool found = false;
    for (int i = 0; !found && i < 49; i++) {
        record = &s_UIDBTable[i];
        if (record->mType == type && strcmp(record->mName, name) == 0)
            found = true;
    }
    if (found)
        return record;
    return 0;
}
#endif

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
