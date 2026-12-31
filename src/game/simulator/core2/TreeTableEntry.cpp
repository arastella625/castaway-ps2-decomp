#include "game/simulator/core2/TTabScratchEntry.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

f32 TreeTableEntry::GetAttenuationValue(bool visible) const
{
    return CalculateAttenuationValue(visible, field_0xc, field_0x8);
}

const TreeTableAd *TreeTableEntry::GetAdByID(int id) const
{
    static TreeTableAd none;
    int i = 0;
    while (i < mAds.size()) {
        if (mAds[i].GetAdID() == id)
            return &mAds[i];
        i++;
    }
    return &none;
}
