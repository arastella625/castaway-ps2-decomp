#include "game/ui/core/OptionsRecon.h"

// SetIsSongEnabled (0x34DAD0) and GetIsSongEnabledByResourceID (0x34DB80) are not written: in
// both the range test branches back to the first `return 0`, which the assembler took for a
// short loop and padded with two nops; tools/asm_filter.py does not model that case.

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

bool OptionsRecon::GetIsSongEnabledByIndex(int genre, int song) const
{
    if (genre < 0)
        return false;
    if (genre >= 6)
        return false;
    return (mMusicSelections[genre] & (1 << song)) != 0;
}

OptionsRecon::OptionsRecon()
{
    ResetToDefaults();
}
