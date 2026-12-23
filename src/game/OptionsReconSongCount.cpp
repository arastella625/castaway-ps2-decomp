#include "game/ui/core/OptionsRecon.h"

// A jump table of its own (0x4DBFF0), so the file holds nothing else (see rebuild/README.md).
// How many songs the genre has; the first has none to choose.
int OptionsRecon::GetMusicGenreSongCount(int genre) const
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
