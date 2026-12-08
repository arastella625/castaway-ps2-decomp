#ifndef GAME_NEWUISTRINGS_H
#define GAME_NEWUISTRINGS_H

#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "common/StringFunctions.h"

// The string tables' rows start with the text.
struct NewUIStrings {
    ELocString mText; // 0x00
};

// GetNewUIString's body (game/EGlobal.cpp), for the functions that inline it:
// EGlobal::GetGenderString and CLoadingScreen::GetLoadString. Making GetNewUIString a wrapper
// around this one copy changes GetNewUIString's own code, so the body is written twice. The
// last test here is written the other way round: inlined, that order puts the game's blocks
// in place (row == 0 leaves 9 words of GetGenderString differing).
inline ELocString EGlobal::GetNewUIStringInline(const char *name, const char *text)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("NewUIStrings");
    const NewUIStrings *row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0 && text == 0) {
        row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, "deprecated_string_message");
    } else if (text != 0 && strlen(text) < 0x404) {
        u16 buffer[0x404];
        const u16 *characters = buffer;
        CopyCharStrToWString(text, buffer, sizeof(buffer));
        // BUG: the string returned points into this stack frame.
        ELocString result;
        result.entry = (const ELocEntry *)&characters;
        return result;
    }
    if (row != 0)
        return row->mText;
    return _emptyString;
}

#endif
