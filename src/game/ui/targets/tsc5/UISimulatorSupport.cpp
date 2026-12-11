#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/GameData.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/UIAUDIO.h"

// Catalog ratings 7 to 13 are skills; 0 to 6 and 14 to 17 are not. Anything outside 0 to 17
// counts as a skill.
bool UISimulatorSupport::IsSkillCatalogRating(int rating)
{
    switch (rating) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return false;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        return true;
    case 14:
    case 15:
    case 16:
    case 17:
        return false;
    }
    return true;
}

// Object type 8 with one of the six plaza shop category bits.
bool UISimulatorSupport::IsPlazaShopObject(u16 type, u16 category)
{
    if (type != 8)
        return false;
    return IsPlazaShopCategory(category);
}

bool UISimulatorSupport::IsPlazaShopCategory(u16 category)
{
    return (category & 0x3f) != 0;
}

bool UISimulatorSupport::SelectedSimIsPet()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        return person->IsPet();
    return false;
}

int UISimulatorSupport::GetSimoleonsPerPetPoint()
{
    return 5;
}

float UISimulatorSupport::GetPlazaSellBackRate()
{
    return 0.5f;
}

// Wii's body: the second Instance() folds into the first's load.
int UISimulatorSupport::play_sound(u32 sound)
{
    if (UIAUDIO::Instance() == 0)
        return 0;
    UIAUDIO::Instance()->PlaySound(sound);
    return 1;
}

// Leaves blueprint mode first when a build tool (interactor types 3 to 7, and 9) is up.
void UISimulatorSupport::set_interactor_to_null()
{
    InteractorModule::InteractorManager *manager = InteractorModule::InteractorManager::GetSingleton();
    int type = manager->GetPlayerInteractorType(0);
    switch (type) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9: {
        InteractorModule::BlueprintInteractor *interactor =
            (InteractorModule::BlueprintInteractor *)manager->GetPlayerInteractor(0, type);
        if (InteractorModule::BlueprintInteractor::m_blueprintMode)
            interactor->ExitBlueprintMode();
        break;
    }
    }
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractorToNull(0);
}

bool UISimulatorSupport::ClearActionMenu()
{
    if (_gd.mHud && ((H2DTarget *)_gd.mHud)->mActionMenu) {
        ((H2DTarget *)_gd.mHud)->mActionMenu->CloseMenuInline(false);
        return true;
    }
    return false;
}
