#include "game/level/MidLotInstanceFactory.h"
#include "game/level/EMidLotInstance.h"

EMidLotInstance *MidLotInstanceFactory::CreateMidLotInstance(int type, MidLotObject *object)
{
    EMidLotInstance *instance = 0;
    switch (type) {
    case 0:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        instance = new EMidLotInstance(object, (EMidLotInstance::eMidLotObjectType)type);
        break;
    case 1:
        instance = new TreeInstance((WindTree::eTreeType)0, object);
        break;
    case 2:
        instance = new TreeInstance((WindTree::eTreeType)1, object);
        break;
    case 3:
        instance = new TreeInstance((WindTree::eTreeType)2, object);
        break;
    case 19:
        instance = new TreeInstance((WindTree::eTreeType)3, object);
        break;
    }
    instance->Init();
    return instance;
}
