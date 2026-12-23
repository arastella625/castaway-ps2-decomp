#include "game/simulator/core2/TTabScratchEntry.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

f32 TreeTableEntry::GetAttenuationValue(bool visible) const
{
    return CalculateAttenuationValue(visible, field_0xc, field_0x8);
}
