#include "game/ui/targets/tsc5/UISimulatorSupport.h"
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
