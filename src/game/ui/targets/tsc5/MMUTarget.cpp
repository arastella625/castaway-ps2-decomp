#include "game/ui/targets/tsc5/MMUTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/simulator/core/NghResFile.h"

extern "C" int strncmp(const char *a, const char *b, unsigned int count); // 0x47CBB0
int AtoI(const char *text);                                              // 0x3E0188, Wii's name

// "MMU_List_<n>" names house n + 1; the result is a new Apt string, empty past the last house.
u16 *MMUTarget::GetLotListItemName(const char *item) const
{
    u32 index = 0;
    if (strncmp("MMU_List_", item, 9) == 0)
        index = AtoI(item + 9);
    if (index < NghResFile::GetNumHouses()) {
        const char *house = GetHouseNameText(index + 1);
        ELocString name = _globals.HouseNameText(house);
        const u16 *characters = name;
        u16 *result = (u16 *)SimsAptMalloc((ewcslen(characters) + 1) * 2);
        ewcscpy(result, characters);
        return result;
    }
    u16 *result = (u16 *)SimsAptMalloc(2);
    result[0] = 0;
    return result;
}
