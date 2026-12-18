#ifndef GAME_UIDB_H
#define GAME_UIDB_H

#include "common/types.h"

// Wii: UIDBData, one named value of the UI database: 12 bytes, a name, a type character
// ('i', 'f' or 's', Wii's UIDBData::eUIDBDataType) and the value, which for a string is a
// pointer to 64 characters.
struct UIDBData {
    enum eUIDBDataType { UIDB_INT = 'i', UIDB_FLOAT = 'f', UIDB_STRING = 's' };

    const char *mName;   // 0x00
    eUIDBDataType mType; // 0x04
    union {
        int mInt;
        u16 *mString;
    };                   // 0x08
};

// Wii: UIDB, the UI database of named values (UIDBGetInt__4UIDBFPCc, UIDBSetInt__4UIDBFPCci).
// The table holds 49 entries, filled by UIDBInit; every function does nothing before it ran.
class UIDB {
public:
    static void UIDBShutdown(); // 0x27BC98
    static int UIDBGetInt(const char *name);                    // 0x27BD20
    static u16 *UIDBGetString(const char *name);                // 0x27BD60
    // 1 when the value was set, 0 when there is no such entry.
    static int UIDBSetInt(const char *name, int value);         // 0x27BD98
    static int UIDBSetString(const char *name, const u16 *text); // 0x27BDE0, 63 characters at most
    static UIDBData *UIDBFindRecord(const char *name, UIDBData::eUIDBDataType type); // 0x27BE78

    static bool s_UIDBInitialized;   // 0x49293C
};

extern UIDBData s_UIDBTable[49]; // 0x511320

#endif
