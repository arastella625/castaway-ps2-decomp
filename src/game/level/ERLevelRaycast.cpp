#include "common/FastSqrt.h"
#include "engine/graphics/RaycastLastHit.h"
#include "engine/resource/ERModel.h"
#include "game/interactor/RayPicker.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ERLevel.h"

#define FLT_MAX 3.40282347e+38F

// 0x18BC78: the box first, then the piece's triangles, in the model's own scale.
bool ERLevel::RaycastIntersectionStaticSubModel(EIStaticSubModel *model, EVec3 &from, EVec3 &dir, EVec3 &hit,
                                                f32 &distance, bool a, RaycastLastHit *last)
{
    EBound3 box(*model->GetBounds());
    distance = FLT_MAX;
    EVec3 origin(from);
    EVec3 boxHit(hit);
    f32 boxDistance = distance;
    if (RayPicker::IntersectRayAABB(origin, dir, box, boxDistance, boxHit)) {
        InstanceData *data = model->GetInstanceData();
        if (!data || !data->mModel)
            return false;
        EMat4 inverse;
        inverse.Invert(*data->mModel->GetScaleMatrix());
        EVec3 start(origin);
        origin *= inverse;
        if (data->mModel->mMdf.field_0x4)
            origin *= 1.0f / 4096.0f;
        int index = model->GetSubModelId();
        ESubModel &piece = data->mModel->mSubModels[index];
        distance = FLT_MAX;
        if (piece.RaycastIntersection(start, origin, dir, hit, distance, true, a, last)) {
            if (last)
                last->mSubModel = index;
            distance = fastsqrtf(distance);
            EMat4 scale;
            scale = *data->mModel->GetScaleMatrix();
            hit *= scale;
            if (data->mModel->mMdf.field_0x4)
                hit *= 4096.0f;
            return true;
        }
    }
    return false;
}
