#ifndef GAME_SIMULATOR_CORE_ICONGROUP_H
#define GAME_SIMULATOR_CORE_ICONGROUP_H

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/utility/StringSet.h"

// Wii: IconGroup, a set of icons that a balloon over a Sim's head can show: the skills, the
// objects and so on. A group's sprites have consecutive IDs, except in group 0.
class IconGroup {
public:
    // Which sprite is behind the icon. Value names ours.
    enum BalloonType { BALLOON_TYPE_0, BALLOON_TYPE_1, BALLOON_TYPE_2 };
    // Field names ours.
    struct IDMap {
        int mGroup;       // 0x00
        s16 mFirstSprite; // 0x04  -1 for a group without sprites
        s16 mStringSet;   // 0x06  a guess: nothing read so far uses it
    };
    enum { kNumGroups = 14, kNumOldStyleSprites = 19 }; // names ours

    int mGroup;                              // 0x00
    ConsoleAutoRefCount<StringSet> mStrings; // 0x04
    const IDMap *mMap;                       // 0x08  null for a group that isn't in the table

    // Wii's names, both.
    static IDMap sIDMaps[kNumGroups];                         // 0x4924C8
    static const s16 sOldStyleSpriteIDs[kNumOldStyleSprites]; // 0x4BC938  group 0's sprites

    // Wii's functions; PS2 inlines them (IconGroupInline.h).
    inline IconGroup(int group);
    inline ~IconGroup();
    inline s16 GetSpriteID(int index) const; // 0 for none
    static s16 GetBalloonSpriteID(BalloonType type); // 0x1F5270
};

#endif
