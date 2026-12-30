#include "game/ui/targets/tsc6/MMSTarget.h"

MMSTarget::MMSTarget() : mMap(0)
{
    UI_OBJECT_FUNCTORS(MMSTarget);
    mBankName = "MMSTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallDraw((UIDrawTable::DrawTablePriority)0x4B);
    mMap = new CHouseSelectMap;
}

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

void MMSTarget::PauseSlideshow()
{
    if (mMap)
        mMap->PauseSlideshow();
}

void MMSTarget::UnpauseSlideshow()
{
    if (mMap)
        mMap->UnpauseSlideshow();
}
