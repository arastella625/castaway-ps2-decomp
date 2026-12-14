#include "game/ui/targets/tsc6/MMSTarget.h"

MMSTarget::~MMSTarget()
{
    delete mMap;
    mMap = 0;
    UIObjectBaseClean();
}

void MMSTarget::Update()
{
    mMap->Update();
}

void MMSTarget::Draw(ERC *rc)
{
    mMap->Draw(rc);
}
