#include "game/simulator/objectdata/XObjLang.h"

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
