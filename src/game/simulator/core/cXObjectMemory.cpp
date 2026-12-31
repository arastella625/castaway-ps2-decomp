#include "game/simulator/core/cXObject.h"

#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/core2/cXPerson.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Wii: MemoryParam, with its two accessors. The field and enumerator names are ours.
class MemoryParam {
public:
    enum Operation { kGet, kSet, kAdd, kSubtract, kGetDominant };
    enum Who { kMeOfStackObject, kStackObjectOfMe, kStackObjectOfLocal, kLocalOfStackObject };

    u8 mOperation; // 0x00
    u8 mWho;       // 0x01
    u8 mMemory;    // 0x02  or the temp that has it
    u8 mFlags;     // 0x03
    u8 mLocal;     // 0x04
    u8 mOwner;     // 0x05
    s16 mData;     // 0x06

    int GetUseTempForMemID() const { return mFlags & 1; }
    int GetUseNeighbors() const { return (mFlags >> 1) & 1; }
};

static inline int ClampMemory(int value)
{
    if (value >= 0)
        return value > 7 ? 7 : value;
    return 0;
}

// Reads or changes what one Sim remembers of another. With neighbours, the stack object and the local
// are neighbour IDs instead of objects.
long cXObject::TryMemory(StackElem *elem, XPrimParam *primParam)
{
    MemoryParam *param = (MemoryParam *)primParam;
    bool get = param->mOperation == MemoryParam::kGet || param->mOperation == MemoryParam::kGetDominant;
    cXPerson *from = 0;
    cXPerson *to = 0;
    s16 fromID = 0;
    s16 toID = 0;
    if (param->GetUseNeighbors()) {
        switch (param->mWho) {
        case MemoryParam::kMeOfStackObject:
            from = GetPerson();
            OBJECT_ERROR_CHECK(from, 0x1c);
            fromID = from->GetNeighborID();
            toID = elem->mStackObject;
            break;
        case MemoryParam::kStackObjectOfMe:
            to = GetPerson();
            OBJECT_ERROR_CHECK(to, 0x1c);
            fromID = elem->mStackObject;
            toID = to->GetNeighborID();
            break;
        case MemoryParam::kStackObjectOfLocal:
            OBJECT_ERROR_CHECK(param->mLocal < elem->mNumLocals, 0x34);
            fromID = elem->mStackObject;
            toID = elem->GetLocals()[param->mLocal];
            break;
        case MemoryParam::kLocalOfStackObject:
            OBJECT_ERROR_CHECK(param->mLocal < elem->mNumLocals, 0x34);
            fromID = elem->GetLocals()[param->mLocal];
            toID = elem->mStackObject;
            break;
        }
    } else {
        cXObject *fromObject;
        cXObject *toObject;
        switch (param->mWho) {
        case MemoryParam::kMeOfStackObject: {
            toObject = mModule->GetObjectFromID(elem->mStackObject);
            OBJECT_ERROR_CHECK(toObject, 0x15);
            from = GetPerson();
            to = toObject->GetPerson();
            OBJECT_ERROR_CHECK(from && to, 0x1c);
            break;
        }
        case MemoryParam::kStackObjectOfMe: {
            fromObject = mModule->GetObjectFromID(elem->mStackObject);
            OBJECT_ERROR_CHECK(fromObject, 0x15);
            to = GetPerson();
            from = fromObject->GetPerson();
            OBJECT_ERROR_CHECK(from && to, 0x1c);
            break;
        }
        case MemoryParam::kStackObjectOfLocal: {
            OBJECT_ERROR_CHECK(param->mLocal < elem->mNumLocals, 0x34);
            toObject = mModule->GetObjectFromID(elem->GetLocals()[param->mLocal]);
            OBJECT_ERROR_CHECK(toObject, 0x15);
            fromObject = mModule->GetObjectFromID(elem->mStackObject);
            OBJECT_ERROR_CHECK(fromObject, 0x15);
            to = toObject->GetPerson();
            from = fromObject->GetPerson();
            OBJECT_ERROR_CHECK(from && to, 0x1c);
            break;
        }
        case MemoryParam::kLocalOfStackObject: {
            OBJECT_ERROR_CHECK(param->mLocal < elem->mNumLocals, 0x34);
            fromObject = mModule->GetObjectFromID(elem->GetLocals()[param->mLocal]);
            OBJECT_ERROR_CHECK(fromObject, 0x15);
            toObject = mModule->GetObjectFromID(elem->mStackObject);
            OBJECT_ERROR_CHECK(toObject, 0x15);
            from = fromObject->GetPerson();
            to = toObject->GetPerson();
            OBJECT_ERROR_CHECK(from && to, 0x1c);
            break;
        }
        }
    }

    s16 value;
    const s16 *ref;
    if (InterpValue(param->mOwner, param->mData, &ref, 0, &value, 0) == -1)
        return -1;
    OBJECT_ERROR_CHECK(!get || ref, 0x13);
    int memory;
    if (param->GetUseTempForMemID()) {
        OBJECT_ERROR_CHECK(param->mMemory < 8, 2);
        memory = mTemps[param->mMemory];
    } else {
        memory = param->mMemory;
    }
    OBJECT_ERROR_CHECK(param->mOperation == MemoryParam::kGetDominant || (memory >= 0 && memory < 8), 0x14);

    if (param->GetUseNeighbors()) {
        switch (param->mOperation) {
        case MemoryParam::kGet:
            value = mModule->GetSimMemory(fromID, toID, memory);
            break;
        case MemoryParam::kAdd:
            mModule->SetSimMemory(fromID, toID, memory,
                                  ClampMemory(mModule->GetSimMemory(fromID, toID, memory) + value));
            break;
        case MemoryParam::kSubtract:
            mModule->SetSimMemory(fromID, toID, memory,
                                  ClampMemory(mModule->GetSimMemory(fromID, toID, memory) - value));
            break;
        case MemoryParam::kGetDominant:
            value = mModule->GetDominantMemory(fromID, toID, 7);
            break;
        case MemoryParam::kSet:
            OBJECT_ERROR_CHECK(value >= 0 && value <= 7, 0x14);
            value = value < 0 ? 0 : value > 7 ? 7 : value;
            mModule->SetSimMemory(fromID, toID, memory, value);
            break;
        }
    } else {
        switch (param->mOperation) {
        case MemoryParam::kGet:
            value = from->GetSimMemory(to, memory);
            break;
        case MemoryParam::kAdd:
            from->SetSimMemory(to, memory, ClampMemory(from->GetSimMemory(to, memory) + value));
            break;
        case MemoryParam::kSubtract:
            from->SetSimMemory(to, memory, ClampMemory(from->GetSimMemory(to, memory) - value));
            break;
        case MemoryParam::kGetDominant:
            value = from->GetDominantMemory(to, 7);
            break;
        case MemoryParam::kSet:
            OBJECT_ERROR_CHECK(value >= 0 && value <= 7, 0x14);
            value = value < 0 ? 0 : value > 7 ? 7 : value;
            from->SetSimMemory(to, memory, value);
            break;
        }
    }
    if (get)
        InterpWriteValue(param->mOwner, param->mData, &ref, value);
    return 1;
}
