#include "game/statemachine/ChangeHouseUnloadHouse.h"

ChangeHouseUnloadHouse::~ChangeHouseUnloadHouse()
{
}

void ChangeHouseUnloadHouse::Update(float seconds)
{
    OwnerSetNextState(3, 0.0f);
}
