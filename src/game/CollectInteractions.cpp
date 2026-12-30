#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core2/cXPerson.h"

// The game has the test's constructor and destructor out of line too, and this function calls
// those. ObjTestSim.h's are inline, so the block is raw storage here.
extern "C" ObjTestSim *ConstructObjTestSim(void *test, cXPerson *person, cXObject *object)
    __asm__("__10ObjTestSimP8cXPersonP8cXObject"); // 0x1DA5A0
extern "C" void DestroyObjTestSim(void *test, int flags) __asm__("_$_10ObjTestSim"); // 0x1DA5D8

struct MenuTest {
    u32 mStorage[7];

    MenuTest(cXPerson *person, cXObject *object) { ConstructObjTestSim(this, person, object); }
    ~MenuTest() { DestroyObjTestSim(this, 2); }
    void AppendInteractionsForMenu(InteractionList &list, int count, bool nearOnly)
    {
        ((ObjTestSim *)this)->AppendInteractionsForMenu(list, count, nearOnly);
    }
};

// What a Sim can do with an object. Of an object of several tiles, each part that has its own
// interactions is asked until `count` are found; a negative number in the definition's word 8
// groups the parts that answer together.
void CollectInteractionsForObject(cXObject *object, InteractionList &list, cXPerson *person, int count,
                                  bool nearOnly)
{
    if (!object || !person)
        return;
    int before = list.size();
    if (object->IsMultiTile()) {
        s16 *def = object->GetDef();
        int group = def[8];
        bool grouped = group < 0;
        u8 *extra = *(u8 **)&def[0x60];
        bool flagged = extra ? extra[9] != 0 : false;
        cXMTObject *part = object->GetMTObject();
        if (!part->IsDynamic() && *(int *)&def[0xe] != 0x437 && *(int *)&def[0xe] != 0x439 && !flagged) {
            for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                if (part->GetDef()[8] < 0) {
                    MenuTest test(person, part);
                    test.AppendInteractionsForMenu(list, count, nearOnly);
                    if (list.size() - before >= count)
                        return;
                }
            }
        } else if (grouped) {
            for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                int other = part->GetDef()[8];
                if (abs(other) == abs(group) && part->GetDef()[8] < 0) {
                    MenuTest test(person, part);
                    test.AppendInteractionsForMenu(list, count, nearOnly);
                    if (list.size() - before >= count)
                        return;
                }
            }
        } else {
            MenuTest test(person, object);
            test.AppendInteractionsForMenu(list, count, nearOnly);
        }
    } else {
        MenuTest test(person, object);
        test.AppendInteractionsForMenu(list, count, nearOnly);
    }
}
