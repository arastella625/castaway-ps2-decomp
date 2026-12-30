#ifndef GAME_LEVEL_MIDLOTINSTANCEFACTORY_H
#define GAME_LEVEL_MIDLOTINSTANCEFACTORY_H

#include "common/types.h"

class EMidLotInstance;
struct MidLotObject;

// Wii: MidLotInstanceFactory, which makes the instance class a type needs: types 1, 2, 3 and
// 19 are trees, type 0 a plain instance. It has no fields.
class MidLotInstanceFactory {
public:
    // Wii keeps it as a function; PS2 inlines it with no null test after the new.
    static MidLotInstanceFactory *GetSingleton()
    {
        if (!s_pSingleton)
            s_pSingleton = new MidLotInstanceFactory;
        return s_pSingleton;
    }
    // The same as a function, which RainEffect calls. Name ours: PS2's is GetSingleton too.
    static MidLotInstanceFactory *InstanceOutOfLine(); // 0x197230
    // Wii: type is EMidLotInstance::eMidLotObjectType.
    EMidLotInstance *CreateMidLotInstance(int type, MidLotObject *object); // 0x18CB00

    static MidLotInstanceFactory *s_pSingleton; // 0x49214C
};

#endif
