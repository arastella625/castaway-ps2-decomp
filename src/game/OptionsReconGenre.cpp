#include "game/ui/core/OptionsRecon.h"

// A jump table of its own (0x4DC010), so the file holds nothing else (see rebuild/README.md).
// The same body as GetMusicGenreSongCount, which the Wii calls and PS2 inlines.
static inline int SongCount(int genre)
{
    switch (genre) {
    case 0:
        return 0;
    case 1:
    case 3:
        return 5;
    case 2:
    case 4:
        return 6;
    case 5:
        return 4;
    }
    return 0;
}

bool OptionsRecon::GetIsMusicGenreEnabled(int genre) const
{
    int count = SongCount(genre);
    for (int i = 0; i < count; i++) {
        if (GetIsSongEnabledByIndex(genre, i))
            return true;
    }
    return false;
}
