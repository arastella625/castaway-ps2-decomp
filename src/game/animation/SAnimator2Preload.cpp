#include "game/animation/SAnimator2.h"

#include "engine/resource/ERAnim.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/EffectsAttachment.h"

// Loads the particle effects that a clip's events of types 10, 16 and 17 name.
void SAnimator2::PreloadEvents(const AnimRef *ref)
{
    ERAnim *anim = (ERAnim *)_animman.GetRef(ref->mId);
    const AnimNotes *notes = 0;
    int count = 0;
    if (anim) {
        count = GetNotes(anim)->mSize;
        notes = GetNotes(anim);
    }
    for (int i = 0; i < count; i++) {
        switch ((*notes)[i].mType) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            break;
        case 10:
        case 16:
        case 17: {
            REffectsAttachment *attachment =
                (REffectsAttachment *)g_effectsAttachmentMan.AddRef((*notes)[i].mName.c_str(), 0, 0);
            if (attachment) {
                PreloadBoneParticleEvent(attachment);
                attachment->DelRef();
            }
            break;
        }
        }
    }
}
