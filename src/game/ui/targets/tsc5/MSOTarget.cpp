#include "game/ui/targets/tsc5/MSOTarget.h"

void MSOTarget::onHelpDialogSelection(int selection)
{
}

void MSOTarget::Update()
{
}

// A shop with no name. The Wii returns its stack slot unset; PS2 returns a null string.
ELocString MSOTarget::GetShopName()
{
    ELocString name;
    name.entry = 0;
    return name;
}

void MSOTarget::InitializeItemManager()
{
}
