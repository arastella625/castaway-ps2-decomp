#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/ObjSelector.h"

bool GuidIsOk(int guid); // 0x32BD70

// The words of an object's definition that this reads. Names ours.
struct EvictDefinition {
    u8 pad_0x0[0x12];
    s16 mType; // 0x12
    u8 pad_0x14[0x8];
    int mGUID; // 0x1c
};

// The code takes the address of the selector's part at 0x1c first and reads the definition from
// there. What the part is isn't known; the name is ours.
struct SelectorPart {
    u8 pad_0x0[0x1c];
    EvictDefinition *mDefinition; // 0x1c  the selector's 0x38
};

inline SelectorPart *GetPart(ObjSelector *selector)
{
    return (SelectorPart *)selector->pad_0x1c;
}

// Whether an evicted family's object of this type goes with them.
bool HoodManager::ShouldObjectBeDeletedOnEvict(ObjSelector *selector)
{
    if (!selector || !GetPart(selector)->mDefinition)
        return false;
    switch (GetPart(selector)->mDefinition->mType) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 9:
    case 15:
    case 34:
        if (GuidIsOk(GetPart(selector)->mDefinition->mGUID))
            return true;
        break;
    }
    return false;
}
