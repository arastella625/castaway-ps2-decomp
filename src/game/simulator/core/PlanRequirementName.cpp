#include "game/simulator/core/Plan.h"

#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

// In a file of its own: rebuild.py reads a jump table until the relocations stop, so another
// function's table right after it would count as part of it.
int Plan::GetRequirementName(int index, ELocString &name) const
{
    if (index < mRequirementKind.size() && index < mRequirementType.size()) {
        switch (mRequirementKind[index]) {
        case kRequireTool:
            switch (mRequirementType[index]) {
            case 1:
                name = _globals.GetPDAString("req_knife");
                break;
            case 2:
                name = _globals.GetPDAString("req_sword");
                break;
            case 3:
                name = _globals.GetPDAString("req_axe");
                break;
            case 4:
                name = _globals.GetPDAString("req_hammer");
                break;
            case 5:
                name = _globals.GetPDAString("req_chisel");
                break;
            case 6:
                name = _globals.GetPDAString("req_hoe");
                break;
            default:
                name = _globals.GetPDAString("header_tools");
                break;
            }
            break;
        case kRequireSkill:
            switch (GetRequirementType(index)) {
            case 9:
                name = _globals.GetPDAString("skill_cooking");
                break;
            case 11:
                name = _globals.GetPDAString("skill_mechanical");
                break;
            case 10:
                name = _globals.GetPDAString("skill_charisma");
                break;
            case 16:
                name = _globals.GetPDAString("skill_body");
                break;
            case 17:
                name = _globals.GetPDAString("skill_logic");
                break;
            case 14:
                name = _globals.GetPDAString("skill_creativity");
                break;
            default:
                name = _globals.GetPDAString("skill_skills");
                break;
            }
            break;
        case kRequireObject:
            switch (mRequirementType[index]) {
            case 1:
                name = _globals.GetPDAString("req_bench");
                break;
            case 2:
                name = _globals.GetPDAString("req_forge");
                break;
            case 3:
                name = _globals.GetPDAString("req_firepit");
                break;
            case 4:
                name = _globals.GetPDAString("req_stove");
                break;
            case 5: {
                ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x328C1154);
                if (selector) {
                    // BUG: with no such object in the game, this runs on into the next case.
                    ELocString shortName = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetShortName();
                    // Emits nothing. The game has all four copies of this, and without it our
                    // compiler merges them; see ObjectModule::SetTutorialObject.
                    asm volatile("");
                    name = shortName;
                    break;
                }
            }
            case 6: {
                ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x1FFD5E86);
                if (selector) {
                    ELocString shortName = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetShortName();
                    asm volatile("");
                    name = shortName;
                    break;
                }
            }
            case 7: {
                ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x3C387FB2);
                if (selector) {
                    ELocString shortName = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetShortName();
                    asm volatile("");
                    name = shortName;
                    break;
                }
            }
            case 8: {
                ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0xECF8703A);
                if (selector) {
                    ELocString shortName = selector->GetMasterSelectorInline()->GetSelectorCatalogResource()->GetShortName();
                    asm volatile("");
                    name = shortName;
                    break;
                }
            }
            default:
                name = _globals.GetPDAString("header_other_objects");
                break;
            }
            break;
        default:
            return 0;
        }
        return 1;
    }
    return 0;
}
