#include "game/simulator/objectdata/XObjLang.h"

void XObjLang::GetTreeTypeName(int type, StringBuffer &name)
{
}

void XObjLang::GetNodeText(Behavior *behavior, s16 treeID, const BehaviorNode *node, StringBuffer &text)
{
}

void XObjLang::GetPrimName(s16 primitive, StringBuffer &name)
{
}

int XObjLang::IsSingleExit(const BehaviorNode *node)
{
    return 0;
}

int XObjLang::CountPrimitives()
{
    return 0;
}

int XObjLang::GetSwizzler()
{
    return 0;
}

XObjLang::XObjLang(ObjSelector *selector) : mSelector(selector)
{
}

// Wii core2. A packed constant operand: the top three bits pick the table (0x1000 the
// object's own, 0x2000 the semi-global's, 0x100 the global's), the next six are added to the
// table ID and the low seven are the index. Kinds 3 to 7 are not constants.
int XObjLang::GetConstantsID(s16 packed, s16 *tableID, int *index)
{
    switch ((packed >> 13) & 7) {
    case 0:
        *tableID = 0x1000;
        break;
    case 1:
        *tableID = 0x2000;
        break;
    case 2:
        *tableID = 0x100;
        break;
    default:
        return 0;
    }
    *tableID += (packed >> 7) & 0x3F;
    *index = packed & 0x7F;
    return 1;
}
