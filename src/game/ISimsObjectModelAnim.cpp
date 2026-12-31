#include "engine/resource/ERAnim.h"
#include "game/ISimsObjectModel.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cXObject.h"

extern bool _ISOM_bUpdateWarn; // 0x49ADDC
extern f32 _dt;                // 0x49FDC4

#define CLAMP01(v) ((v) >= 0.0f ? ((v) <? 1.0f) : 0.0f)

// Wii: functions of the class, except the object's animation flag, which is cXObject's
// GetObjAnimFlag. All inlined on PS2.
static inline u32 GetAnimationID(ISimsObjectModel *model, const ObjAnimDef *def)
{
    if (model->mObject && (model->mObject->GetDataOutOfLine(0x38) & 1))
        return (u32)model->GetAnimRefByIndex(model->mObject->GetData(0x23), _ISOM_bUpdateWarn);
    return def->mAnimationID;
}

inline bool ISimsObjectModel::ShouldAnimStartBlendIn(u32 id)
{
    bool blend = false;
    if (mAnimDef.GetAnimationID() && id)
        blend = true;
    return blend;
}

inline bool ISimsObjectModel::ShouldAnimStartImmediate(u32 id) { return id != 0; }
inline bool ISimsObjectModel::ShouldKillAllAnimTracks(u32 id) { return id == 0; }

// The clip goes to where it would be after `time` seconds, for an object that waited for another.
inline void ISimsObjectModel::AnimStartBlendIn(u32 id, f32 time)
{
    EACTrack *track = mAnimController.SetTrackAnim((eTrackFlags)1, id, 3, -1.0f, 0);
    if (track && track->mAnim.Ptr()) {
        f32 length = (int)track->mAnim->field_0x14 * 0.001f;
        f32 pos = mAnimController.GetGlobalSpeed() * time / length;
        mAnimController.SetTrackPos(track, CLAMP01(pos), true);
    }
    mAnimMode = 2;
}

inline void ISimsObjectModel::AnimStartImmediate(u32 id, f32 time)
{
    EACTrack *track = mAnimController.SetTrackAnim((eTrackFlags)1, id, 0, 0.0f, 0);
    if (track && track->mAnim.Ptr()) {
        f32 length = (int)track->mAnim->field_0x14 * 0.001f;
        f32 pos = mAnimController.GetGlobalSpeed() * time / length;
        mAnimController.SetTrackPos(track, CLAMP01(pos), true);
    }
    mAnimMode = 1;
}

inline void ISimsObjectModel::KillAllAnimTracks()
{
    mAnimController.StopAllTracks();
    mAnimMode = 0;
    if (mPreloadAnim) {
        _animman.DelRefAsync(mPreloadAnim, (EResourceManager::DelRefMode)1);
        mPreloadAnim = 0;
    }
}

inline void ISimsObjectModel::StartNewAnimTrack(const ObjAnimDef *def, bool restart)
{
    u32 id;
    if (mObject) {
        if (mObject->GetDataOutOfLine(0x38) & 1)
            id = (u32)GetAnimRefByIndex(mObject->GetData(0x23), _ISOM_bUpdateWarn);
        else
            id = def->mAnimationID;
    } else {
        id = def->mAnimationID;
    }
    if (mAnimDef.GetAnimationID() != id || restart) {
        if (mAnimController.mTracks) {
            mAnimTime = 0.0f;
            mNextNote = 0;
            mReplayNotes = true;
            field_0x5bc = 0;
            mEvents.erase(mEvents.begin(), mEvents.end());
            f32 waited = 0.0f;
            if (id && mObject && mObject->GetSyncObject() && !mObject->SyncObjectIsReady(&waited)) {
                mObject->TagGraphicsField();
                return;
            }
            mAnimController.Enable(true, mOrient);
            field_0x4f4_0 = 0;
            field_0x514 = 0.0f;
            if (ShouldAnimStartBlendIn(id) == true && !restart)
                AnimStartBlendIn(id, waited);
            else if (ShouldAnimStartImmediate(id) == true)
                AnimStartImmediate(id, waited);
            else if (ShouldKillAllAnimTracks(id) == true)
                KillAllAnimTracks();
            mAnimDef.SetAnimationID(id);
        }
    }
}

inline void ISimsObjectModel::ProcessPropertyEventTags(const ObjAnimDef *def, f32 speed)
{
    ERAnim *anim = 0;
    u32 id;
    if (mObject) {
        if (mObject->GetDataOutOfLine(0x38) & 1)
            id = (u32)GetAnimRefByIndex(mObject->GetData(0x23), _ISOM_bUpdateWarn);
        else
            id = def->mAnimationID;
    } else {
        id = def->mAnimationID;
    }
    if (id)
        anim = (ERAnim *)_animman.GetRef(id);
    if (anim) {
        mAnimTime += _dt * (speed * 1000.0f);
        int elapsed = (int)mAnimTime;
        mAnimTime -= elapsed;
        if (elapsed) {
            int next = processAnimEvents(anim, mNextNote, elapsed, false);
            if (mEvents.size())
                mNextNote = next + 1;
            else
                mNextNote += elapsed;
            int length = 0;
            if (anim)
                length = anim->field_0x14;
            if (mReplayNotes && mNextNote > length && mAnimController.GetMainTrack()) {
                mEvents.erase(mEvents.begin(), mEvents.end());
                switch (mAnimController.GetMainTrack()->field_0x11) {
                case 1:
                    mNextNote = length;
                case 2:
                    field_0x5bc = 1;
                    break;
                default:
                    mNextNote -= length;
                    processAnimEvents(anim, 0, mNextNote, false);
                    break;
                }
            }
        }
    }
}

void ISimsObjectModel::UpdateAnimTrack(const ObjAnimDef *def, bool restart)
{
    f32 speed;
    if (field_0x5c0)
        speed = 0.0f;
    else
        speed = GetSimulator()->GetMode() == 1 ? GetSimulator()->GetSpeedMultiplier() : 1.0f;
    StartNewAnimTrack(def, restart);
    ProcessPropertyEventTags(def, speed);
    field_0x514 += _dt;
    mAnimController.SetGlobalSpeed(speed);
    UpdateTracks();
}
