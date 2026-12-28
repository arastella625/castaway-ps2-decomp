#include "common/StringFunctions.h"
#include "engine/resource/ERAnim.h"
#include "game/ISimsObjectModel.h"
#include "game/animation/EParticleObj.h"
#include "game/animation/EffectsAttachment.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cXObject.h"

// The result is whether the note is one the interaction waits for.
bool ISimsObjectModel::animEventHandler(const ERAnim *anim, const EAnimNote &note, int index, int early)
{
    switch (note.mType) {
    case 0:
        break;
    case 5:
        if (!field_0x5bc) {
            if (Globs::pSound) {
                if (mObject)
                    Globs::pSound->PlayBySource(note.mName.c_str(), mObject->GetID(), early, false);
                else
                    Globs::pSound->PlayBySource(note.mName.c_str(), 0, early, false);
            }
        }
        break;
    case 6:
    {
        int event = AtoI(note.mName.c_str());
        mEvents.push_back(event);
        return true;
    }
    case 0xa:
    case 0x10:
    case 0x11:
    case 0x12: {
        NLIteratorPtrType *position = 0;
        const REffectsAttachment *effect =
            (const REffectsAttachment *)g_effectsAttachmentMan.GetRef(note.mName.c_str());
        if (effect) {
            for (position = mParticles.Head(); position; position = position->mNext) {
                if (mParticles.GetValue(position)->mAttachment == effect)
                    break;
            }
        }
        if (!position && note.mType != 0x12) {
            mParticlesOff = 0;
            Effects::EParticleObj *particle = new Effects::EParticleObj;
            EMat4 orient;
            if (note.mType == 0x10)
                particle->field_0x10 = 1;
            GetOrient(orient);
            mAnimDef.SetEffectAttachmentId(EResourceManager::CalcId(note.mName.c_str(), true));
            if (particle->CreateEffects(orient, 0.0f, (const ObjAnimDef *)&mAnimDef))
                mParticles.AddTail(particle);
            else
                delete particle;
        } else if (note.mType != 0x11) {
            mParticlesOff = 1;
            mParticles.Delete(position);
        }
        break;
    }
    }
    return false;
}

#ifdef NON_MATCHING
// 0x334610: 11 of 118 words differ. In the first loop the index and the notes' offset have each
// other's registers ($s1, $s2); the second loop is right. Tried: the index, `when`, `early` and the
// end as locals of either loop or of both, a while loop, a reference to the note, `continue`, and
// the comparisons turned round. `lead` has to be one variable for both loops.
// The notes of a clip between two times, in order, or backwards from its end. A sound (type 5)
// starts 400 early, and `early` is how far before the clip's start that would be. The result is
// the time of the earliest note that wants to be asked again.
int ISimsObjectModel::processAnimEvents(const ERAnim *anim, int time, int elapsed, bool backwards)
{
    int count = 0;
    const TArray<EAnimNote, TArrayERAnimAllocator> *notes = 0;
    if (anim) {
        count = anim->mNotes.GetCount();
        notes = &anim->mNotes;
    }
    int result;
    int lead;
    if (!backwards) {
        result = time + elapsed;
        for (int i = 0; i < count; i++) {
            lead = 0;
            int when;
            if ((*notes)[i].mType == 5)
                lead = 400;
            when = (*notes)[i].field_0x0 - lead;
            int early = 0;
            if (when < 0) {
                early = when;
                when = 0;
            }
            if (when >= time && (elapsed < 0 || when < time + elapsed)) {
                if (animEventHandler(anim, (*notes)[i], i, early) && result > when)
                    result = (*notes)[i].field_0x0;
            }
        }
    } else {
        int i = count - 1;
        int start = anim->field_0x14 - time;
        result = start - elapsed;
        for (; i >= 0; i--) {
            lead = 0;
            int when;
            if ((*notes)[i].mType == 5)
                lead = 400;
            when = (*notes)[i].field_0x0 - lead;
            int early = 0;
            if (when < 0) {
                early = when;
                when = 0;
            }
            if (when <= start && (elapsed < 0 || when > start - elapsed)) {
                if (animEventHandler(anim, (*notes)[i], i, early) && result < when)
                    result = (*notes)[i].field_0x0;
            }
        }
    }
    return result;
}
#endif
