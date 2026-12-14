#include "game/ui/targets/cas/CASGridTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/targets/cas/CasMediator.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/UIDB.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// The buffer has three bytes per grid item, at least three. "CGR_showKissCode", "CGR_NewInv"
// and "CGR_UnavInv" are recognised and answered with an empty string.
int CASGridTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc((mTotalItems > 0 ? mTotalItems : 1) * 3);
    result[0] = 0;
    if (strcmp("CGR_firstSelect", name) == 0) {
        Sprintf(result, "%d", ConvertCurUIFocusToCharDescriptionField(mMediator->GetEditSimDescription()));
    } else if (strcmp("CGR_showKissCode", name) == 0) {
    } else if (strcmp("CGR_TotInv", name) == 0) {
        Sprintf(result, "%d", mTotalItems);
    } else if (strcmp("CGR_NewInv", name) == 0) {
    } else if (strcmp("CGR_UnavInv", name) == 0) {
    }
    strlen(result);
    return (int)result;
}

int CASGridTarget::GetLocalizable(const char *name)
{
    return 0;
}

// Empty on PS2: the Wii tracks the pointer over the grid here.
void CASGridTarget::Update()
{
}

void CASGridTarget::Initialize()
{
    if (!mMediator || !mMediator->mNavTarget)
        return;
    mFilter = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())
                  ->AddFilter(0, "Cas_Grid_Filter", 100);
    CASTargetTSC6 *nav = mMediator->mNavTarget;
    mFocus = nav->GetCurrentUIFocus();
    mFemale = UIDB::UIDBGetInt("CAS_gender") == 1;
    mTotalItems = 0;
    if (!nav->GetCASTarget())
        return;
    CasSimDescription *sim = mMediator->GetEditSimDescription();
    if (!sim) {
        mTotalItems = 0;
        return;
    }
    Sim::eTattooLocation location;
    Character::eBodyPart part;
    if (ConvertUiFocusToBodyTextureType(mFocus, location))
        mTotalItems = sim->GetValidTattooIndexes(location, mIndexes);
    else if (ConvertUiFocusToBodyPart(mFocus, part))
        mTotalItems = sim->GetValidClothingSetIndexes(part, mIndexes);
}

bool CASGridTarget::ConvertUiFocusToBodyPart(u32 focus, Character::eBodyPart &part)
{
    switch (focus) {
    case 0xc:
    case 0x1d:
        part = (Character::eBodyPart)0x1c;
        break;
    case 0x20:
        part = (Character::eBodyPart)0x1b;
        break;
    case 0x1e:
        part = (Character::eBodyPart)0x21;
        break;
    case 0x1f:
        part = (Character::eBodyPart)0x1d;
        break;
    case 0x23:
        part = (Character::eBodyPart)0x1e;
        break;
    case 0x25:
        part = (Character::eBodyPart)0x1f;
        break;
    case 0x26:
        part = (Character::eBodyPart)0x20;
        break;
    case 0x28:
        part = (Character::eBodyPart)0x23;
        break;
    case 0x29:
        part = (Character::eBodyPart)0x24;
        break;
    case 0x2a:
        part = (Character::eBodyPart)0x22;
        break;
    default:
        return false;
    }
    return true;
}

bool CASGridTarget::ConvertUiFocusToBodyTextureType(u32 focus, Sim::eTattooLocation &location)
{
    switch (focus) {
    case 0x21:
        location = (Sim::eTattooLocation)3;
        return true;
    }
    return false;
}
