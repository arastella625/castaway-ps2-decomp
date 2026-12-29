#include "game/ui/core/UIQDTarget.h"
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

UIQDTarget::~UIQDTarget()
{
    UIObjectBaseClean();
}
