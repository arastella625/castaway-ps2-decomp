#include "game/ui/targets/tsc6/MMSTarget.h"

void MMSTarget::Update()
{
    mMap->Update();
}

void MMSTarget::Draw(ERC *rc)
{
    mMap->Draw(rc);
}
