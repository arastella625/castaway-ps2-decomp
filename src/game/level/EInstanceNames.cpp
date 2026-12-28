#include "engine/graphics/EInstance.h"
#include "game/level/EIStaticModel.h"
#include "game/level/Emitter.h"
#include "game/level/EResource.h"

// Each instance names itself and reports its type. Where the Wii calls
// EResource::GetResName, the PS2 inlines it to its constant "N/A".

const char *EInstance::GetInstName(InstType &type)
{
    type = INST_TYPE_NONE;
    return "Unnamed inst type";
}

const char *EIStaticModel::GetInstName(EInstance::InstType &type)
{
    type = EInstance::INST_TYPE_STATIC_MODEL;
    if (mData.mModel)
        return mData.mModel->GetResName();
    return "Unnamed Model";
}

const char *EIStaticSubModel::GetInstName(EInstance::InstType &type)
{
    // Read before the store, as the Wii's GetModel call does; the reference could alias it.
    EResource *model = mData.mModel;
    type = EInstance::INST_TYPE_SUB_MODEL;
    if (model)
        return model->GetResName();
    return "Unnamed Model";
}

const char *Emitter::GetInstName(EInstance::InstType &type)
{
    EResource *resource = mSource->mResource;
    type = EInstance::INST_TYPE_EMITTER;
    if (resource)
        return resource->GetResName();
    return "Unnamed Emitter";
}
