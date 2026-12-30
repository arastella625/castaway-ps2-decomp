#ifndef GAME_UI_TARGETS_TSC5_MSSTARGET_H
#define GAME_UI_TARGETS_TSC5_MSSTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: MSSTarget, the music-selection screen that the options screen (O2TTarget) opens and
// keeps at +0x280. A song is bit `song` of its genre's word; genre 0 is never listed.
class MSSTarget : public UIObjectBase {
public:
    UIDialog mDialog;   // 0x88
    int field_0x11c;    // cleared by the constructor
    int mGenre;         // 0x120  the line "MSS_hilite" names. Names ours.
    int mSong;          // 0x124
    u32 mSelections[6]; // 0x128  Wii +0x150
    // The names the movie asks GetLocalizable for: "mss_genre_1", "mss_song_1_1" and
    // "mss_artist_1_1" on. The first of each is unused. Names ours.
    char mGenreNames[6][16];      // 0x140
    char mSongNames[6][16][16];   // 0x1a0
    char mArtistNames[6][16][16]; // 0x7a0

    MSSTarget();                                                   // 0x2CC038
    virtual ~MSSTarget();                                          // 0x2E3908
    virtual void SetVariable(const char *name, const char *value); // 0x2CC7B0
    virtual int GetVariable(const char *name);                     // 0x2E3A50, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2E3AF8, a u16 *
    virtual void Update();                                         // 0x2E3B98, empty
    virtual void Draw(ERC *erc);                                   // 0x2E3BA0, empty

    // True when a selection differs from the options'.
    bool MusicSelectionsModified() const; // 0x2E3BA8
    // Back to the first song.
    int ResetSelection(); // 0x2E3BF8
    // Copies the options' selections here; 0 when there are no options.
    int RememberMusicSelections(); // 0x2E3C08
    // Copies the selections to the options; 0 when there are no options.
    int CommitMusicSelections(); // 0x2E3C60
    // "1" or "0" for every song of genres 1 to 5, the genres separated by commas.
    int get_MSS_entries(char *entries); // 0x2E3CB8
    int getSongCount(int genre) const;  // 0x2E3DB8
    bool setIsMusicEnabled(int genre, int song, bool enabled); // 0x2E3DF0
    bool getIsMusicEnabled(int genre, int song) const;         // 0x2E3E68
};

#endif
