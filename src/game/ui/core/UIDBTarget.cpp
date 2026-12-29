#include "game/ui/core/UIDBTarget.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"

UIDBTarget::UIDBTarget()
{
    UI_OBJECT_FUNCTORS(UIDBTarget);
    mBankName = "UIDBTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("uidb:");
    InstallSetVariableCommand("uidb:");
}

UIDBTarget::~UIDBTarget()
{
    UIObjectBaseClean();
}

// A string's value is the 16-bit text itself.
void UIDBTarget::SetVariable(const char *name, const char *value)
{
    int length = strlen(name);
    if (length == 0 || name == 0 || value == 0)
        return;
    char type[0x80];
    char entry[0x80];
    int colons = 0;
    int typeLength = 0;
    int entryLength = 0;
    type[0] = 0;
    entry[0] = 0;
    for (int i = 0; i < length; i++) {
        if (name[i] == ':') {
            colons++;
        } else if (colons == 1) {
            type[typeLength++] = name[i];
            type[typeLength] = 0;
        } else if (colons == 2) {
            entry[entryLength++] = name[i];
            entry[entryLength] = 0;
        }
    }
    strlen(type);
    strlen(entry);
    if (colons != 2 || strlen(type) == 0 || strlen(entry) == 0)
        return;
    if (type[0] == 'i') {
        int number;
        Sscanf(value, "%d", &number);
        UIDB::UIDBSetIntInline(entry, number);
    } else if (type[0] == 'f') {
        UIDB::UIDBSetFloat(entry, AtoF(value));
    } else if (type[0] == 's') {
        UIDB::UIDBSetStringInline(entry, (const u16 *)value);
    }
}

int UIDBTarget::GetVariable(const char *name)
{
    int length = strlen(name);
    if (length == 0 || name == 0)
        return 0;
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    char type[0x80];
    char entry[0x80];
    int colons = 0;
    int typeLength = 0;
    int entryLength = 0;
    type[0] = 0;
    entry[0] = 0;
    for (int i = 0; i < length; i++) {
        if (name[i] == ':') {
            colons++;
        } else if (colons == 1) {
            type[typeLength++] = name[i];
            type[typeLength] = 0;
        } else if (colons == 2) {
            entry[entryLength++] = name[i];
            entry[entryLength] = 0;
        }
    }
    strlen(type);
    strlen(entry);
    if (type[0] == 'i') {
        int number = UIDB::UIDBGetIntInline(entry);
        Sprintf(result, "%d", number);
        strlen(result);
        return (int)result;
    } else if (type[0] == 'f') {
        f32 number = UIDB::UIDBGetFloat(entry);
        SPRINTF_FLOAT(result, "%f", number);
        strlen(result);
        return (int)result;
    } else if (type[0] == 's') {
        u16 *text = UIDB::UIDBGetStringInline(entry);
        if (text) {
            char *utf8 = (char *)SimsAptMalloc(0x2000);
            UCS2ToUTF8(text, ewcslen(text) + 1, utf8);
            SimsAptFreeFunc(result);
            strlen(utf8);
            return (int)utf8;
        }
    }
    SimsAptFreeFunc(result);
    return 0;
}
