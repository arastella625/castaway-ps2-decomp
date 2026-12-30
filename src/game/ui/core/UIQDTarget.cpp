#include "game/ui/core/UIQDTarget.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc5/KNLTarget.h"
#include "game/ui/targets/s2c/K2YTarget.h"
#include "game/ui/core/MoneyString.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "game/simulator/utility/BString2.h"
#include "game/UIDB.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

UIQDTarget::UIQDTarget()
{
    UI_OBJECT_FUNCTORS(UIQDTarget);
    mBankName = "UIQDTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("qd:");
}

int UIQDTarget::GetVariable(const char *name)
{
    int length = strlen(name);
    if (length < 7 || name == 0)
        return 0;
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    // The fields between colons: the second is the table, the fourth the row. The third is
    // copied and never read.
    char table[0x80];
    char unused[0x80];
    char row[0x80];
    int colons = 0;
    int tableLength = 0;
    int unusedLength = 0;
    int rowLength = 0;
    table[0] = 0;
    unused[0] = 0;
    row[0] = 0;
    for (int i = 0; i < length; i++) {
        if (name[i] == ':') {
            colons++;
        } else if (colons == 1) {
            table[tableLength++] = name[i];
            table[tableLength] = 0;
        } else if (colons == 2) {
            unused[unusedLength++] = name[i];
            unused[unusedLength] = 0;
        } else if (colons == 3) {
            row[rowLength++] = name[i];
            row[rowLength] = 0;
        }
    }
    strlen(table);
    strlen(table);
    strlen(row);
    strlen(row);
    if (strcmp("NewUIStrings", table) == 0)
        ewcscpy(text, _globals.GetNewUIString(row, 0));
    else if (strcmp("PDAStrings", table) == 0)
        ewcscpy(text, _globals.GetPDAString(row));
    else if (strcmp("HouseData", table) == 0)
        ewcscpy(text, _globals.HouseNameText(row));
    UIQDSubstitutionStrings(text);
    char *result = (char *)SimsAptMalloc(0x2000);
    UCS2ToUTF8(text, ewcslen(text) + 1, result);
    SimsAptFreeFunc(text);
    strlen(result);
    return (int)result;
}

u16 *UIQDTarget::GetQuickdataText(const char *name)
{
    int length = strlen(name);
    if (length < 7 || name == 0)
        return 0;
    char table[0x80];
    char unused[0x80];
    char row[0x80];
    table[0] = 0;
    int colons = 0;
    int tableLength = 0;
    int unusedLength = 0;
    int rowLength = 0;
    unused[0] = 0;
    row[0] = 0;
    for (int i = 0; i < length; i++) {
        if (name[i] == ':') {
            colons++;
        } else if (colons == 1) {
            table[tableLength++] = name[i];
            table[tableLength] = 0;
        } else if (colons == 2) {
            unused[unusedLength++] = name[i];
            unused[unusedLength] = 0;
        } else if (colons == 3) {
            row[rowLength++] = name[i];
            row[rowLength] = 0;
        }
    }
    strlen(table);
    strlen(table);
    strlen(row);
    strlen(row);
    const u16 *text = 0;
    if (strcmp("NewUIStrings", table) == 0)
        text = _globals.GetNewUIString(row, 0);
    else if (strcmp("PDAStrings", table) == 0)
        text = _globals.GetPDAString(row);
    else if (strcmp("HouseData", table) == 0)
        text = _globals.HouseNameText(row);
    else if (strcmp("HUDStrings", table) == 0)
        text = _globals.GetNewUIString(row, 0);
    return (u16 *)text;
}

// The tags, 16-bit.
#define TAG_MONEY2 (const u16 *)"<\0m\0o\0n\0e\0y\0" "2\0>\0"
#define TAG_MONEY (const u16 *)"<\0m\0o\0n\0e\0y\0>\0"
#define TAG_PET_POINTS (const u16 *)"<\0p\0e\0t\0_\0p\0o\0i\0n\0t\0s\0>\0"
#define TAG_ATM_SIMOLEONS (const u16 *)"<\0a\0t\0m\0_\0s\0i\0m\0o\0l\0e\0o\0n\0s\0>\0"
#define TAG_ATM_PET_POINTS (const u16 *)"<\0a\0t\0m\0_\0p\0e\0t\0_\0p\0o\0i\0n\0t\0s\0>\0"
#define TAG_KENNEL_COST (const u16 *)"<\0k\0e\0n\0n\0e\0l\0_\0c\0o\0s\0t\0>\0"
#define TAG_SLOT (const u16 *)"<\0#\0>\0"
#define TAG_SIZE (const u16 *)"<\0s\0i\0z\0e\0>\0"
#define TAG_P1_FIRST_NAME (const u16 *)"<\0p\0" "1\0_\0f\0i\0r\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_P1_LAST_NAME (const u16 *)"<\0p\0" "1\0_\0l\0a\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_FIRST_NAME (const u16 *)"<\0f\0i\0r\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_LAST_NAME (const u16 *)"<\0l\0a\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_KB_FIRST_NAME (const u16 *)"<\0k\0b\0_\0f\0i\0r\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_KB_LAST_NAME (const u16 *)"<\0k\0b\0_\0l\0a\0s\0t\0_\0n\0a\0m\0e\0>\0"
#define TAG_KB_CURRENT (const u16 *)"<\0k\0b\0_\0c\0u\0r\0r\0e\0n\0t\0>\0"
#define TAG_MOTIVE_NAME (const u16 *)"<\0m\0o\0t\0i\0v\0e\0_\0n\0a\0m\0e\0>\0"
#define TAG_HOUR (const u16 *)"<\0h\0o\0u\0r\0>\0"
#define TAG_HOURS24 (const u16 *)"<\0h\0o\0u\0r\0s\0" "2\0" "4\0>\0"
#define TAG_MINUTES (const u16 *)"<\0m\0i\0n\0u\0t\0e\0s\0>\0"
#define TAG_SECONDS (const u16 *)"<\0s\0e\0c\0o\0n\0d\0s\0>\0"
#define TAG_MERIDIAN (const u16 *)"<\0m\0e\0r\0i\0d\0i\0a\0n\0>\0"
#define TAG_DAYOFWEEK (const u16 *)"<\0d\0a\0y\0o\0f\0w\0e\0e\0k\0>\0"
#define TAG_UNLOCK_ASPIRATION_POINTS \
    (const u16 *)"<\0u\0n\0l\0o\0c\0k\0_\0a\0s\0p\0i\0r\0a\0t\0i\0" \
    "o\0n\0_\0p\0o\0i\0n\0t\0s\0>\0"
#define TAG_CUSTOM_SUBST_1 (const u16 *)"<\0c\0u\0s\0t\0o\0m\0_\0s\0u\0b\0s\0t\0_\0" "1\0>\0"
#define TAG_CUSTOM_SUBST_2 (const u16 *)"<\0c\0u\0s\0t\0o\0m\0_\0s\0u\0b\0s\0t\0_\0" "2\0>\0"

// UIObjectBase's functions, which are inlined here.
static inline int MakeNumberString(int number, u16 *out)
{
    if (out == 0)
        return 0;
    char text[32];
    memset(text, 0, sizeof(text));
    int length = Sprintf(text, "%d", number);
    UTF8ToUCS2(text, length, out);
    out[length] = 0;
    return 1;
}

static inline int MakePetPointString(int amount, u16 *out, bool a)
{
    if (out == 0)
        return 0;
    StackString2<256> text;
    GetMoneyString(amount, text, a ? MONEY_STRING_2 : MONEY_STRING_0);
    ewcscpy(out, text.c_str());
    return 1;
}

int UIQDTarget::UIQDSubstitutionStrings(u16 *text)
{
    int found = false;
    int size = ewcslen(text);
    if (ewcschr(text, '<')) {
        u16 *out = (u16 *)MainHeap()->MallocWrapper(0x1000, 0);
        out[0] = 0;
        int length = 0;
        int i = 0;
        int done = false;
        do {
            if (text[i] == '<') {
                if (ewcsncmp(&text[i], TAG_MONEY2, 8) == 0) {
                    i += 8;
                    ewcscat(out, UIDB::UIDBGetStringInline("simoleonsP2"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_MONEY, 7) == 0) {
                    i += 7;
                    ewcscat(out, UIDB::UIDBGetStringInline("simoleons"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_PET_POINTS, 12) == 0) {
                    i += 12;
                    u16 failed[32];
                    ewcscpy(failed, (const u16 *)"S\0u\0b\0s\0t\0.\0 \0F\0a\0i\0l\0e\0d\0");
                    ewcscat(out, failed);
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_ATM_SIMOLEONS, 15) == 0) {
                    i += 15;
                    u16 number[32];
                    MakeNumberString(UISimulatorSupport::GetSimoleonsPerPetPoint(), number);
                    ewcscat(out, number);
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_ATM_PET_POINTS, 16) == 0) {
                    i += 16;
                    u16 number[32];
                    MakeNumberString(1, number);
                    ewcscat(out, number);
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_KENNEL_COST, 13) == 0) {
                    i += 13;
                    u16 cost[32];
                    MakePetPointString(KNLTarget::GetCostPerDay(), cost, true);
                    ewcscat(out, cost);
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_SLOT, 3) == 0) {
                    i += 3;
                    int slot = UIDB::UIDBGetIntInline("SelectedSaveGame");
                    BString2 string;
                    char number[16];
                    Sprintf(number, "%d", slot + 1);
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_SIZE, 6) == 0) {
                    i += 6;
                    int value = UIDB::UIDBGetIntInline("XBoxSaveGameAdditionalBlocksRequired");
                    char number[16];
                    Sprintf(number, "%d", value);
                    BString2 string;
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_P1_FIRST_NAME, 15) == 0) {
                    i += 15;
                    ewcscat(out, UIDB::UIDBGetStringInline("Player1FirstName"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_P1_LAST_NAME, 14) == 0) {
                    i += 14;
                    ewcscat(out, UIDB::UIDBGetStringInline("Player1LastName"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_FIRST_NAME, 12) == 0) {
                    i += 12;
                    ewcscat(out, UIDB::UIDBGetStringInline("Player1FirstName"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_LAST_NAME, 11) == 0) {
                    i += 11;
                    const u16 *name;
                    if (UIDB::UIDBGetIntInline("PlayerNumber") == 0)
                        name = UIDB::UIDBGetStringInline("Player1LastName");
                    else
                        name = UIDB::UIDBGetStringInline("Player2LastName");
                    ewcscat(out, name);
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_KB_FIRST_NAME, 15) == 0) {
                    i += 15;
                    ewcscat(out, K2YTarget::GetCurrentEntry());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_KB_LAST_NAME, 14) == 0) {
                    i += 14;
                    ewcscat(out, UIDB::UIDBGetStringInline("Player1LastName"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_KB_CURRENT, 12) == 0) {
                    i += 12;
                    ewcscat(out, K2YTarget::GetCurrentEntry());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_MOTIVE_NAME, 13) == 0) {
                    i += 13;
                    ewcscat(out, UIDB::UIDBGetStringInline("Motive_Name"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_HOUR, 6) == 0) {
                    i += 6;
                    int value = UIDB::UIDBGetIntInline("hours");
                    char number[16];
                    Sprintf(number, "%d", value);
                    BString2 string;
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_HOURS24, 9) == 0) {
                    i += 9;
                    int value = UIDB::UIDBGetIntInline("hours24");
                    char number[16];
                    Sprintf(number, "%02d", value);
                    BString2 string;
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_MINUTES, 9) == 0) {
                    i += 9;
                    int value = UIDB::UIDBGetIntInline("mins");
                    char number[16];
                    Sprintf(number, "%02d", value);
                    BString2 string;
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_SECONDS, 9) == 0) {
                    i += 9;
                    int value = UIDB::UIDBGetIntInline("secs");
                    char number[16];
                    Sprintf(number, "%02d", value);
                    BString2 string;
                    string.assignDebug(number);
                    ewcscat(out, string.c_str());
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_MERIDIAN, 10) == 0) {
                    i += 10;
                    ewcscat(out, UIDB::UIDBGetStringInline("meridian"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_DAYOFWEEK, 11) == 0) {
                    i += 11;
                    ewcscat(out, UIDB::UIDBGetStringInline("dayofweek"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_UNLOCK_ASPIRATION_POINTS, 26) == 0) {
                    const u16 *points = UIDB::UIDBGetStringInline("unlock_aspiration_points");
                    i += 26;
                    ewcscat(out, points);
                    length = ewcslen(out);
                    found = true;
                    // BUG: these two tags are 16 long. The 14 compared are the same, so the second is never
                    // reached, and the last two characters stay in the text.
                } else if (ewcsncmp(&text[i], TAG_CUSTOM_SUBST_1, 14) == 0) {
                    i += 14;
                    ewcscat(out, UIDB::UIDBGetStringInline("Custom_Subst_1"));
                    length = ewcslen(out);
                    found = true;
                } else if (ewcsncmp(&text[i], TAG_CUSTOM_SUBST_2, 14) == 0) {
                    i += 14;
                    ewcscat(out, UIDB::UIDBGetStringInline("Custom_Subst_2"));
                    length = ewcslen(out);
                    found = true;
                } else {
                    out[length] = text[i];
                    length++;
                    out[length] = 0;
                    i++;
                }
            } else if (text[i] == 0) {
                out[length] = text[i];
                i++;
                length++;
                done = true;
            } else {
                out[length] = text[i];
                length++;
                i++;
                out[length] = 0;
            }
        } while (!done && i < size);
        if (found) {
            ewcscpy(text, out);
            ewcslen(text);
        }
        MainHeap()->Free(out);
    }
    return found;
}

UIQDTarget::~UIQDTarget()
{
    UIObjectBaseClean();
}
