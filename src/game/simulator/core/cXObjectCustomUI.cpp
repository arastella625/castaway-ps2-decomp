#include "game/simulator/core/cXObject.h"

#include "game/GameData.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/KBXTarget.h"
#include "game/ui/targets/tsc5/NV5Target.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Wii's name, a static of TryCustomUI there: a screen this primitive opened is still up.
extern int sbModalDialogDisplayed; // 0x4928BC

// The primitive's operand. Its first word is the screen. Names ours.
enum CustomUI {
    kUIMode = 0,       // GameData::GotoXamMode with temps 1 to 3
    kUI1 = 1,
    kUIInventory = 2,  // comes back with the chosen object in temp 0 and its place in temp 1
    kUINameNeighbor = 3,
    kUICrafting = 4,   // temp 0: the station, 1 to 8. Comes back with the plan
    kUIToken = 5       // comes back with the token chosen from the inventory
};


// The number H2DTarget::AutolaunchCrafting knows the station by, from the station counted from 0.
static inline int CraftingStation(s16 station)
{
    int id = 0;
    switch (station) {
    case 0:
        id = 0x1a;
        break;
    case 1:
        id = 0x1b;
        break;
    case 2:
        id = 0x1c;
        break;
    case 3:
        id = 0x1d;
        break;
    case 4:
        id = 0x1e;
        break;
    case 5:
        id = 0x1f;
        break;
    case 6:
        id = 0x20;
        break;
    case 7:
        id = 0x21;
        break;
    }
    return id;
}

// The primitive that opens one of the game's own screens. It returns 4 until it has closed. 1 or 0 is then what the
// player answered.
long cXObject::TryCustomUI(StackElem *elem, XPrimParam *primParam)
{
    s16 *param = (s16 *)primParam;
    long result = 1;
    if (overrideDialogReturnCode == 4) {
        if (sbModalDialogDisplayed)
            return 4;
        bool open = false;
        switch (*param) {
        case kUIMode: {
            s16 mode = GetTemp(1);
            s16 lot = GetTemp(2);
            s16 level = GetTemp(3);
            OBJECT_ERROR_CHECK(mode >= 0 && mode < 0xe, 0x14);
            if (!_gd.GotoXamMode(mode, lot, level)) {
                sbModalDialogDisplayed = 0;
                return 0;
            }
            sbModalDialogDisplayed = 1;
            result = 4;
            break;
        }
        case kUI1:
        case kUIInventory:
        case kUIToken:
            open = true;
            break;
        case kUINameNeighbor:
            KBXTarget::SetNeighborToBeNamed(GetNeighborhood()->FindNeighborByIDInline(GetTemp(0)));
            open = true;
            break;
        case kUICrafting: {
            int station = CraftingStation(mTemps[0] - 1);
            if (station) {
                if (!_gd.mHud->AutolaunchCrafting(station)) {
                    sbModalDialogDisplayed = 0;
                    return 0;
                }
                sbModalDialogDisplayed = 1;
                result = 4;
            }
            break;
        }
        }
        if (open) {
            if (!_gd.CustomUiMode(*param)) {
                sbModalDialogDisplayed = 0;
                return 1;
            }
            sbModalDialogDisplayed = 1;
            result = 4;
        }
    } else {
        result = overrideDialogReturnCode == 1;
        s16 screen = *param;
        sbModalDialogDisplayed = 0;
        switch (screen) {
        case kUIMode:
        case kUI1:
            break;
        case kUIInventory:
            SetTemp(0, CreateOOWObjectByGuid(NV5Target::m_ReturnGUID));
            SetTemp(1, NV5Target::m_ReturnInventoryIndex);
            result = 1;
            break;
        case kUIToken:
            SetTemp(0, NV5Target::m_ReturnInventoryTokenId);
            result = 1;
            break;
        case kUINameNeighbor:
            result = 1;
            break;
        case kUICrafting: {
            SetTemp(0, _gd.mHud->GetCraftingResult());
            result = 1;
            if (!GetTemp(0))
                result = 0;
            break;
        }
        }
        overrideDialogReturnCode = 4;
    }
    return result;
}

// Wii's name. A new object of the type, not in the world. Its ID, 0 when there is no such type.
int cXObject::CreateOOWObjectByGuid(int guid)
{
    if (guid) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUIDInline(guid);
        if (selector)
            return mModule->MakeNewOutOfWorldObject(selector, 0);
    }
    return 0;
}
