#ifndef GAME_ISIMSOBJECTMODELORIENT_H
#define GAME_ISIMSOBJECTMODELORIENT_H

#include "common/EVec3Length.h"
#include "game/ISimsObjectModel.h"
#include "game/level/EIPointLight.h"
#include "game/level/EISpotLight.h"

// Wii: SwapXY__5EMat4Fv.
static inline void SwapXY(EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        f32 x = mat.m[i][0];
        mat.m[i][0] = mat.m[i][1];
        mat.m[i][1] = x;
    }
}

// Wii: ISimsObjectModel::OrientSubObjects.
static inline void OrientSubObjects(ISimsObjectModel *model)
{
    for (NLIteratorPtrType *node = model->mSubModels.Head(); node; node = node->mNext)
        TNodeList<ISimInstance *>::GetValue(node)->OrientSubObject(model->mObject);
}

#endif
