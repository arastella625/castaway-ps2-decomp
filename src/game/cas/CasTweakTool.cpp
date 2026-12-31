#include "game/cas/CasTweakTool.h"

CasTweakTool::~CasTweakTool()
{
}

void CasTweakTool::SetCamera(const EVec3 &position, const EVec3 &target)
{
    mPosition = position;
    mTarget = target;
}

void CasTweakTool::GetCamera(EVec3 &position, EVec3 &target) const
{
    position = mPosition;
    target = mTarget;
}
