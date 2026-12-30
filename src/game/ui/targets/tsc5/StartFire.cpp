#define CTILEPT_DECLARE_ONLY
#include "common/StringFunctions.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/objectdata/XObjLang.h"

int StartFireAtObjectLoc(cXObject *object, ObjSelector *fire); // 0x22A090

// Sets fire to an object that can burn (bit 5 of its variable 0x28), looking at up to a hundred
// tiles of level 1 at random.
int StartFire()
{
    ObjSelector *fire = GetObjectFolder()->GetSelectorByGUID(0x24C95F99);
    if (!fire)
        return 0;
    int tries = 100;
    int width = GetFixedWorld()->GetXSize();
    int height = GetFixedWorld()->GetYSize();
    while (tries--) {
        int x = rand() % width;
        int y = rand() % height;
        s16 id = GetObjectModule()->GetTileObjectID(CTilePt(x, y, 1));
        cXObject *object = GetObjectModule()->GetObjectFromID(id);
        if (object && (((u16)object->GetData(0x28) >> 5) & 1)) {
            StartFireAtObjectLoc(object, fire);
            return 1;
        }
    }
    return 0;
}
