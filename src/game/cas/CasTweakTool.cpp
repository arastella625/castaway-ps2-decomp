#include "game/cas/CasTweakTool.h"

CasTweakTool::~CasTweakTool()
{
}

void CasTweakTool::SetCamera(const EVec3 &position, const EVec3 &target)
{
    mPosition = position;
    mTarget = target;
}
