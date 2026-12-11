#include "game/ui/targets/tsc5/MSSTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/OptionsRecon.h"

int MSSTarget::CommitMusicSelections()
{
    if (_globals.mOptionsRecon == 0)
        return 0;
    for (u32 i = 0; i < 6; i++)
        _globals.mOptionsRecon->mMusicSelections[i] = mSelections[i];
    return 1;
}
