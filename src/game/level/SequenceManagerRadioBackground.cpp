#include "game/level/SequenceManager.h"

// A jump table of its own, so the file holds nothing else (see rebuild/README.md). Each slide
// has its own three-word table of resource ids (character, model, animation), 16 bytes apart
// on PS2; slide 0 has none. The test lets index 3 through, which on PS2 reads the
// padding word (0) and on the Wii, whose tables are 12 bytes apart, the next slide's first id.
// BUG? The Wii tests the same bound, so the source had it.
u32 SequenceManager::GetRadioBackgroundResourceID(u32 slide, eAssetIndex asset)
{
    if (asset >= 0 && asset <= 3) {
        switch (slide) {
        case 0:
            return kRadioBackground0[asset];
        case 1:
            return kRadioBackground1[asset];
        case 2:
            return kRadioBackground2[asset];
        case 3:
            return kRadioBackground3[asset];
        case 4:
            return kRadioBackground4[asset];
        case 5:
            return kRadioBackground5[asset];
        case 6:
            return kRadioBackground6[asset];
        }
        return 0;
    }
    return 0;
}
