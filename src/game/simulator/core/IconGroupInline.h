#ifndef GAME_SIMULATOR_CORE_ICONGROUPINLINE_H
#define GAME_SIMULATOR_CORE_ICONGROUPINLINE_H

// IconGroup's members that PS2 inlines everywhere. Apart from IconGroup.h, which files that only
// want the static function include.
#include "game/simulator/core/IconGroup.h"

inline IconGroup::IconGroup(int group)
{
    if (group >= 0 && group < kNumGroups && sIDMaps[group].mGroup == group) {
        mGroup = group;
        mMap = &sIDMaps[group];
    } else {
        mGroup = 0;
        mMap = 0;
    }
}

inline IconGroup::~IconGroup()
{
    mGroup = 0;
    mMap = 0;
    mStrings = (StringSet *)0;
}

inline s16 IconGroup::GetSpriteID(int index) const
{
    if (mMap && mMap->mFirstSprite != -1)
        return mMap->mFirstSprite + index;
    if (mGroup == 0 && index >= 0 && index < kNumOldStyleSprites)
        return sOldStyleSpriteIDs[index];
    return 0;
}

#endif
