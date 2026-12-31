// cXObject::TryFindFunctionalObject, in a file of its own: its jump table has an even number of
// entries, so in cXObjectPrims.cpp the next function's table follows it with no gap, and the
// rebuild's check of a jump table reads on into that one.
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

// How much each tile of distance takes off a score.
extern f32 gFunctionalScoreDistanceAttenuation; // 0x492324  Wii's name; 3

// Find the best object that has a functional tree (an entry point), and make it the stack object.
class FindFunctionalObjectParam {
public:
    s16 mFunction; // 0x00  0 to 0xf, as in primitive 0x14; not every one can be searched for
};

// The object with the highest score: its own data for that function (or 50 when it has none), as its check tree
// leaves it in data 0x42, less the distance. The least a usable object scores is 1.
long cXObject::TryFindFunctionalObject(StackElem *elem, XPrimParam *primParam)
{
    FindFunctionalObjectParam *param = (FindFunctionalObjectParam *)primParam;
    int data;
    int entry;
    switch (param->mFunction) {
    case 0xb:
        data = 0x27;
        entry = 0x1c;
        break;
    case 0x3:
        data = 0x24;
        entry = 0x15;
        break;
    case 0x7:
        data = 0x26;
        entry = 0x19;
        break;
    case 0x8:
        data = -1;
        entry = 0x1a;
        break;
    case 0x2:
        data = 0x21;
        entry = 0x14;
        break;
    case 0x6:
        data = 0x25;
        entry = 0x18;
        break;
    case 0xa:
        data = 0x3d;
        entry = 0xe;
        break;
    case 0x0:
        data = 0x1f;
        entry = 0x12;
        break;
    case 0x1:
        data = 0x20;
        entry = 0x13;
        break;
    case 0xe:
        data = 0xf;
        entry = 0x1d;
        break;
    case 0xc:
        data = 0x40;
        entry = 0x10;
        break;
    case 0xf:
        data = -1;
        entry = 0x20;
        break;
    default:
        return 0;
    }
    f32 best = 0.0f;
    cXObject *found = 0;
    for (cXObject *object = mModule->mFirst; object; object = object->GetNext()) {
        if (object->GetData(0x19) > 0)
            continue;
        if (object->IsBurning())
            continue;
        ObjectFunctionTable *table = object->mSelector->GetFnTable();
        if (!table->HasFunction(entry))
            continue;
        if (data == -1) {
            SetData(0x42, 0x32);
        } else {
            s16 value = object->GetData(data);
            SetData(0x42, value);
            if (!value)
                continue;
        }
        int tree = table->GetCheckTreeID(entry);
        if (tree) {
            if (!RunCheckTree(object->mSelector->mBehavior, object->GetID(), tree, 0))
                continue;
            if (!GetData(0x42))
                continue;
        }
        f32 score = GetData(0x42);
        score -= CalcShortDistanceInline(object) * gFunctionalScoreDistanceAttenuation;
        if (score < 1.0f)
            score = 1.0f;
        if (score > best) {
            best = score;
            found = object;
        }
    }
    if (found) {
        elem->mStackObject = found->GetID();
        return 1;
    }
    return 0;
}
