#include "common/EGlobal.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ERLevel.h"
#include "game/level/Emitter.h"
#include "game/CameraDirector.h" // last: its string ends on eight bytes, which the constants need

// The two functions and the emitter's name stay together: the rebuild can only check the
// functions' constants up to the string that follows them in the game.
static const f32 kNoHit = 3.40282347e+38f;    // 0x4B1BC8
static const f32 kNoHeight = 3.40282347e+38f; // 0x4B1BCC

// Wii: RaycastLastHit::Reset, inlined on PS2.
static inline void Reset(RaycastLastHit *last)
{
    last->mModelID = 0xffffffff;
    last->mInstance = -1;
    last->field_0x8 = -1;
    last->field_0xc = -1;
    last->field_0x10 = -1;
    last->field_0x14 = 0;
    last->mTimesDelayed = 0;
    last->mPosition.Set(0.0f, 0.0f, kNoHit);
    last->mValid = 1;
}

// The outer lots' pieces: the short list when there is one, or what the level has.
#define GET_OUTER_PIECE(piece, index)                        \
    EIStaticSubModel *piece = 0;                             \
    if (mNumInstances2af80) {                                \
        piece = (EIStaticSubModel *)mInstances2af84[index]; \
    } else {                                                 \
        EInstance *instance = mInstances[index];             \
        if (instance)                                        \
            piece = instance->GetStaticSubModel();           \
    }

// With a last hit the piece it was on is tried first.
bool ERLevel::FindOuterLotInteresection(EVec3 &from, EVec3 &dir, EVec3 &hit, f32 &distance, RaycastLastHit *last)
{
    if (!mNumInstances)
        return false;
    int first = field_0x2ad14 + field_0x2ad18;
    if (last) {
        EIStaticSubModel *model = 0;
        if (mNumInstances2af80) {
            model = (EIStaticSubModel *)mInstances2af84[0];
        } else {
            EInstance *instance = mInstances[first];
            if (instance)
                model = instance->GetStaticSubModel();
        }
        if (!model || !model->GetInstanceData()->mModel)
            return false;
        if (last->mModelID != model->GetInstanceData()->mModel->GetResId()) {
            Reset(last);
            last->mModelID = model->GetInstanceData()->mModel->GetResId();
        }
    }
    if (last && last->mInstance != -1) {
        GET_OUTER_PIECE(piece, last->mInstance)
        if (piece && RaycastIntersectionStaticSubModel(piece, from, dir, hit, distance, false, last))
            return true;
    }
    bool found = false;
    int count;
    int start;
    if (mNumInstances2af80) {
        count = mNumInstances2af80;
        start = 0;
    } else {
        count = mNumOuterLotInstances;
        start = first;
    }
    for (int i = start; i < count; i++) {
        GET_OUTER_PIECE(piece, i)
        if (piece && RaycastIntersectionStaticSubModel(piece, from, dir, hit, distance, true, last)) {
            found = true;
            if (last)
                last->mInstance = i;
        }
    }
    return found;
}

bool ERLevel::FindOuterLotIntersectionDown(const EVec3 &pos, f32 distance, f32 &height, RaycastLastHit *last)
{
    if (_globals.mHouse) {
        if (last) {
            bool same = false;
            if (last->mPosition.x == pos.x && last->mPosition.y == pos.y && last->mPosition.z != kNoHeight)
                same = true;
            else if (last->mPosition.x == 0.0f && last->mPosition.y == 0.0f && !last->mValid
                     && last->mPosition.x == pos.x && last->mPosition.y == pos.y)
                same = true;
            if (same && !last->mTimesDelayed) {
                if (last->mValid)
                    height = last->mPosition.z;
                return last->mValid;
            }
        }
        if (m_raycastThreshold && last) {
            if (m_raycastThisFrame >= m_raycastThreshold) {
                m_raycastThrottled++;
                last->mTimesDelayed++;
                if (last->mValid) {
                    height = last->mPosition.z;
                    last->mValid = 0;
                    return true;
                }
                return true;
            }
            if (m_raycastDelayed > 0 && !last->mTimesDelayed) {
                if (last->mValid) {
                    height = last->mPosition.z;
                    last->mValid = 0;
                    return true;
                }
                return true;
            }
            last->mTimesDelayed = 0;
            m_raycastThisFrame++;
        }
        EVec3 from(pos);
        from.z += distance;
        EVec3 dir(0.0f, 0.0f, -1.0f);
        EVec3 hit;
        f32 length;
        if (_globals.mHouse->mLevel->FindOuterLotInteresection(from, dir, hit, length, last)) {
            height = hit.z;
            if (last) {
                last->mPosition = hit;
                last->mValid = 1;
            }
            return true;
        }
        if (last) {
            if (last->mPosition.z == kNoHeight)
                last->mPosition.z = 0.0f;
            last->mPosition.x = pos.x;
            last->mPosition.y = pos.y;
            last->mValid = 0;
        }
    }
    return false;
}

const char *Emitter::GetInstName(EInstance::InstType &type)
{
    EResource *resource = mSource->mResource;
    type = EInstance::INST_TYPE_EMITTER;
    if (resource)
        return resource->GetResName();
    return "Unnamed Emitter";
}
