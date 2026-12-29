#ifndef GAME_UIDB_H
#define GAME_UIDB_H

#include "common/types.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"

// Wii: UIDBData, one named value of the UI database: 12 bytes, a name, a type character
// ('i', 'f' or 's', Wii's UIDBData::eUIDBDataType) and the value, which for a string is a
// pointer to 64 characters.
struct UIDBData {
    enum eUIDBDataType { UIDB_INT = 'i', UIDB_FLOAT = 'f', UIDB_STRING = 's' };

    const char *mName;   // 0x00
    eUIDBDataType mType; // 0x04
    union {
        int mInt;
        f32 mFloat;
        u16 *mString;
    };                   // 0x08
};

// Wii: UIDB, the UI database of named values (UIDBGetInt__4UIDBFPCc, UIDBSetInt__4UIDBFPCci).
// The table holds 49 entries, filled by UIDBInit; every function does nothing before it ran.
class UIDB {
public:
    static void UIDBInit();     // 0x273A58  Wii's name
    static void UIDBShutdown(); // 0x27BC98
    static int UIDBGetInt(const char *name);                    // 0x27BD20
    // Wii's names, inlined on PS2 (UIDBTarget), as are the next three of the others' bodies.
    static f32 UIDBGetFloat(const char *name)
    {
        if (!s_UIDBInitialized)
            return 0.0f;
        UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_FLOAT);
        if (record)
            return record->mFloat;
        return 0.0f;
    }
    static int UIDBSetFloat(const char *name, f32 value)
    {
        if (!s_UIDBInitialized)
            return 0;
        UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_FLOAT);
        if (record) {
            record->mFloat = value;
            return 1;
        }
        return 0;
    }
    static u16 *UIDBGetString(const char *name);                // 0x27BD60
    // 1 when the value was set, 0 when there is no such entry.
    static int UIDBSetInt(const char *name, int value);         // 0x27BD98
    static int UIDBSetString(const char *name, const u16 *text); // 0x27BDE0, 63 characters at most
    static UIDBData *UIDBFindRecord(const char *name, UIDBData::eUIDBDataType type); // 0x27BE78

    static int UIDBGetIntInline(const char *name);
    static u16 *UIDBGetStringInline(const char *name);
    static int UIDBSetIntInline(const char *name, int value);
    static int UIDBSetStringInline(const char *name, const u16 *text);
    static bool s_UIDBInitialized;   // 0x49293C
};

extern UIDBData s_UIDBTable[49]; // 0x511320

// The bodies UIDBTarget has inline.
inline int UIDB::UIDBGetIntInline(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_INT);
    if (record)
        return record->mInt;
    return 0;
}

inline u16 *UIDB::UIDBGetStringInline(const char *name)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record)
        return record->mString;
    return 0;
}

inline int UIDB::UIDBSetIntInline(const char *name, int value)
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

inline int UIDB::UIDBSetStringInline(const char *name, const u16 *text)
{
    if (!s_UIDBInitialized)
        return 0;
    UIDBData *record = UIDBFindRecord(name, UIDBData::UIDB_STRING);
    if (record) {
        int length = ewcslen(text);
        if (length >= 0x40)
            length = 0x3f;
        ewcsncpy(record->mString, text, length);
        ewcscpy(record->mString + length, (const u16 *)"\0");
        return 1;
    }
    return 0;
}

#endif
