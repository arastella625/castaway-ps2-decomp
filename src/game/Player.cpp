#include "game/GameData.h"
#include "common/EGlobal.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

Player::Player()
{
    mPrimaryNeighbor = 0;
    mPiMenu = 0;
}

Neighbor *Player::GetSelectedNeighbor()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        return GetNeighborhood()->FindNeighborByID(person->GetNeighborID());
    return 0;
}
