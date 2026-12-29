#include "game/ui/targets/tsc5/MSSTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "game/AptViewer.h"
#include "game/ui/core/OptionsRecon.h"

// "loaded" through strcpy is a call only when the compiler cannot see the string.
static const char sLoaded[] = "loaded";

MSSTarget::MSSTarget() : field_0x11c(0), mGenre(1), mSong(0)
{
    memset(mSelections, 0, sizeof(mSelections));
    memset(mGenreNames, 0, sizeof(mGenreNames));
    memset(mSongNames, 0, sizeof(mSongNames));
    RememberMusicSelections();
    UI_OBJECT_FUNCTORS(MSSTarget);
    mBankName = "MSSTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("MSS_exists");
    InstallGetVariableCommand("MSS_entries");
    InstallSetVariableCommand("MSS_hilite");
    InstallSetVariableCommand("MSS_enable");
    InstallSetVariableCommand("MSS_play");
    InstallSetVariableCommand("MSS_stop");
    InstallAudio("MSS_SndBrowse", 0x64AC15);
    InstallAudio("MSS_SndHit", 0x374BDCEA);
    for (u32 genre = 1; genre < 6; genre++) {
        Sprintf(mGenreNames[genre], "mss_genre_%d", genre);
        InstallGetLocalizableCommand(mGenreNames[genre]);
        u32 count = getSongCount(genre);
        for (u32 song = 0; song < count; song++) {
            Sprintf(mSongNames[genre][song], "mss_song_%d_%d", genre, song + 1);
            InstallGetLocalizableCommand(mSongNames[genre][song]);
            Sprintf(mArtistNames[genre][song], "mss_artist_%d_%d", genre, song + 1);
            InstallGetLocalizableCommand(mArtistNames[genre][song]);
        }
    }
}

MSSTarget::~MSSTarget()
{
    UIObjectBaseClean();
}

// Wii: gMSSMusicIDs, each genre's songs, 16 to a genre.
extern u32 gMSSMusicIDs[6][16]; // 0x499AB8

// The movie: "MSS_hilite" with "<genre>_<song>", the song counted from 1; "MSS_enable" with 0
// or 1 for the highlighted song; "MSS_play" and "MSS_stop".
void MSSTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("MSS_hilite", name)) {
        Sscanf(value, "%d_%d", &mGenre, &mSong);
        mSong--;
    } else if (varcmp("MSS_enable", name)) {
        setIsMusicEnabled(mGenre, mSong, AtoI(value) != 0);
    } else if (varcmp("MSS_play", name)) {
        if (mGenre < 0)
            return;
        if (mGenre < 6 && (u32)mSong < (u32)getSongCount(mGenre))
            _pActualAudio->PlayMusic(EPMDesc(gMSSMusicIDs[mGenre][mSong], true));
    } else if (varcmp("MSS_stop", name)) {
        _pActualAudio->StopMusic();
    }
}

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

bool MSSTarget::MusicSelectionsModified() const
{
    if (_globals.mOptionsRecon == 0)
        return false;
    for (u32 i = 0; i < 6; i++)
        if (_globals.mOptionsRecon->mMusicSelections[i] != mSelections[i])
            return true;
    return false;
}

int MSSTarget::ResetSelection()
{
    mGenre = 1;
    mSong = 0;
    return 1;
}

int MSSTarget::RememberMusicSelections()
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
