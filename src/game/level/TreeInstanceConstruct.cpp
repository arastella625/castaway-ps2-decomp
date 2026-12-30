#include "game/animation/WindTree.h"
#include "game/level/EMidLotInstance.h"

TreeInstance::TreeInstance(WindTree::eTreeType type, MidLotObject *object)
    : EMidLotInstance(object, kMidLotObject0)
{
    mBranchStyle = type;
}
