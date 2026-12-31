#include "game/ui/core/OptionsRecon.h"

extern u32 gMSSMusicIDs[6][16]; // 0x499AB8  Wii's name

// The genre a music resource id stands for, 1 to 5, or 0.
int OptionsRecon::GetMusicGenreIndex(u32 id) const
{
    if (id == 0x759CE2B3)
        return 1;
    if (id == 0xFD1F51BD)
        return 2;
    if (id == 0x2E929E36)
        return 3;
    if (id == 0x5CEC94B2)
        return 4;
    if (id == 0xD2A8CF28)
        return 5;
    return 0;
}

// The bodies below are in the game's order.
bool OptionsRecon::SetIsSongEnabled(int genre, int song, bool enabled)
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    if (enabled)
        mMusicSelections[genre] |= 1 << song;
    else
        mMusicSelections[genre] &= ~(1 << song);
    return true;
}

// The game has this both out of line and inside the next function.
inline bool OptionsRecon::GetIsSongEnabledByIndexInline(int genre, int song) const
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    return (mMusicSelections[genre] & (1 << song)) != 0;
}

bool OptionsRecon::GetIsSongEnabledByIndex(int genre, int song) const
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    return (mMusicSelections[genre] & (1 << song)) != 0;
}

bool OptionsRecon::GetIsSongEnabledByResourceID(int genre, u32 id) const
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    for (u32 i = 0; i < 16; i++) {
        if (gMSSMusicIDs[genre][i] == id)
            return GetIsSongEnabledByIndexInline(genre, i);
    }
    return false;
}

OptionsRecon::OptionsRecon()
{
    ResetToDefaults();
}
