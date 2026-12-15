#include "game/ui/targets/tsc5/MSSTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/ui/core/OptionsRecon.h"

// "loaded" through strcpy is a call only when the compiler cannot see the string.
static const char sLoaded[] = "loaded";

int MSSTarget::GetVariable(const char *name)
{
    char *text = (char *)SimsAptMalloc(0x400);
    if (text == 0)
        return 0;
    text[0] = 0;
    if (varcmp("MSS_entries", name))
        get_MSS_entries(text);
    else if (varcmp("MSS_exists", name))
        strcpy(text, sLoaded);
    strlen(text);
    return (int)text;
}

int MSSTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    ELocString string = _globals.GetPDAString(name);
    const u16 *characters = string;
    if (characters)
        ewcscpy(text, characters);
    ewcslen(text);
    doUIQDStringSubstitution(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

void MSSTarget::Update()
{
}

void MSSTarget::Draw(ERC *erc)
{
}

int MSSTarget::ResetSelection()
{
    if (_globals.mOptionsRecon == 0)
        return 0;
    for (u32 i = 0; i < 6; i++)
        mSelections[i] = _globals.mOptionsRecon->mMusicSelections[i];
    return 1;
}

int MSSTarget::CommitMusicSelections()
{
    if (_globals.mOptionsRecon == 0)
        return 0;
    for (u32 i = 0; i < 6; i++)
        _globals.mOptionsRecon->mMusicSelections[i] = mSelections[i];
    return 1;
}

int MSSTarget::get_MSS_entries(char *entries)
{
    if (entries == 0)
        return 0;
    entries[0] = 0;
    for (int genre = 1; genre < 6; genre++) {
        if (entries[0])
            strcat(entries, ",");
        int count = getSongCount(genre);
        for (int song = 0; song < count; song++)
            strcat(entries, getIsMusicEnabled(genre, song) ? "1" : "0");
    }
    return 1;
}

int MSSTarget::getSongCount(int genre) const
{
    if (_globals.mOptionsRecon == 0)
        return 0;
    return _globals.mOptionsRecon->GetMusicGenreSongCount(genre);
}

// Not matched: tools/asm_filter.py stops on it. The song test branches back to the first
// `return false`, a loop of two instructions, which the game's assembler padded with two nops;
// the filter does not do that for a branch outside `.set noreorder`.
#ifdef NON_MATCHING
bool MSSTarget::setIsMusicEnabled(int genre, int song, bool enabled)
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    if (song < 0 || song >= 32)
        return false;
    if (enabled)
        mSelections[genre] |= 1 << song;
    else
        mSelections[genre] &= ~(1 << song);
    return true;
}
#endif

bool MSSTarget::getIsMusicEnabled(int genre, int song) const
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    if (song < 0 || song >= 32)
        return false;
    return (mSelections[genre] & (1 << song)) != 0;
}
