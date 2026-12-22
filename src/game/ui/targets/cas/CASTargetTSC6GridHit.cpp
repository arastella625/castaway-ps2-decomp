#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/ui/targets/cas/CASGridTarget.h"

// A cell of the clothing grid was chosen (value 1) or the grid was closed (0). Choosing wears
// the item, by its inventory ID when it has one and by its clothing set otherwise. The first
// time a dyeable item is chosen, a dialog explains dyes; neighborhood event flag 0 remembers it.
void CASTargetTSC6::SetVariable_CGR_Hit(const char *value)
{
    if (!mFlags[10])
        return;
    if (AtoI(value)) {
        if (mGridTarget->GetHighlightedOption() == -1)
            return;
        mDyeCounts[9] = mGridTarget->GetHighlightedClothingItemInstanceID();
        InventoryItems *inventory = CasUtils::GetCASInventory();
        if (inventory) {
            inventory->GetDyesInInventory(mDyeCounts);
            if (mDyeCounts[9] > 0 && !GetNeighborhood()->GetEventFlag(0) && !CasUtils::UseArchetype() &&
                GetMediator()->GetEditSimDescription()) {
                Character::eBodyPart part = mGridTarget->GetCurrentUIFocusBodyPart();
                CasSimDescription *sim = GetMediator()->GetEditSimDescription();
                if (part != 0x28 && part != 0x7f) {
                    SimBodyPart *bodyPart = sim->GetBodyPart(part);
                    if ((bodyPart->flags & 0x80) && bodyPart->GetNumPossibleTextureVariations() > 1) {
                        GetNeighborhood()->SetEventFlag(0, true);
                        SpawnOKDialog(_globals.GetNewUIString("cas_dye_tutorial", 0), (const u16 *)"");
                    }
                }
            }
        }
        int change = 0;
        if (mGridTarget->ConvertCurUIFocusToChangeEvent(change)) {
            if (mDyeCounts[9] > 0 && !CasUtils::UseArchetype())
                GetMediator()->PostEvent(CasEventChangeCharacter(
                    (CasEventChangeCharacter::CharacterPart)change, (CasEventChangeCharacter::ChangeType)3,
                    mDyeCounts[9], 0, false));
            else
                GetMediator()->PostEvent(CasEventChangeCharacter(
                    (CasEventChangeCharacter::CharacterPart)change, CasEventChangeCharacter::CHANGE_TYPE_DONE,
                    mGridTarget->GetHighlightedOption(), 0, false));
        }
        mFlags.setFlag(17, false);
        if (mGridTarget)
            delete mGridTarget;
        mGridTarget = 0;
        OverlayNewFlashScreen((eScreenName)11, 0);
    } else {
        mFlags.setFlag(17, false);
        if (mGridTarget)
            delete mGridTarget;
        mGridTarget = 0;
        if (mCurrentState.mScreenID == 8)
            RestorePreviousFlashScreen(true);
        else
            RefreshFlashUIScreen(mCurrentState);
    }
}
