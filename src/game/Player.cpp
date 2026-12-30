#include "game/GameData.h"
#include "common/EGlobal.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core2/cXPerson.h"

Player::Player()
{
    mPrimaryNeighbor = 0;
    mPiMenu = 0;
}

void Player::Reset(int)
{
    if (!mPiMenu)
        mPiMenu = new FlashPiMenu;
    if (!mCamera)
        mCamera = new ESimsCam;
    if (mCamera)
        mCamera->Init();
}

Neighbor *Player::GetSelectedNeighbor()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        return GetNeighborhood()->FindNeighborByID(person->GetNeighborID());
    return 0;
}

extern const EVec3 g_interactorColor; // 0x525350  name ours

const EVec3 &Player::GetInteractorColor() const
{
    return g_interactorColor;
}

// The first member of the selected family that has a neighbour.
Neighbor *Player::GetPrimaryNeighbor()
{
    Neighborhood *hood = GetNeighborhood();
    Family *family = hood->GetFamily(_gd.GetSelectedFamily());
    Neighbor *neighbor = 0;
    if (family) {
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
            FamilyMember *member = family->GetIndexedMember(i);
            if (member) {
                neighbor = hood->FindNeighborByGUID(member->mGUID);
                break;
            }
        }
    }
    mPrimaryNeighbor = neighbor;
    return neighbor;
}
