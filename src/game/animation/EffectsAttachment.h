#ifndef GAME_ANIMATION_EFFECTSATTACHMENT_H
#define GAME_ANIMATION_EFFECTSATTACHMENT_H

#include "common/eastl.h"
#include "engine/manager/EffectsAttachmentManager.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/REffectsAttachment.h"
#include "game/animation/AnimProps.h"

// What SAnimator2's source files read of the attachment and clip resources, whose own headers
// leave these parts unmapped.

extern EffectsAttachmentManager g_effectsAttachmentMan; // 0x582080

typedef eastl::vector<AttachmentNode, eastl::allocator> AttachmentNodes;

// REffectsAttachment's list of nodes, at 0x14 (Wii the same).
inline const AttachmentNodes &GetNodes(const REffectsAttachment *attachment)
{
    return *(const AttachmentNodes *)attachment->pad_0x14;
}

// Wii: TArray<EAnimNote>, a clip's events, at 0x98 of it.
struct AnimNotes {
    EAnimNote *mData; // 0x0
    int mSize;        // 0x4

    const EAnimNote &operator[](int i) const { return mData[i]; }
};
inline const AnimNotes *GetNotes(const ERAnim *anim)
{
    return (const AnimNotes *)&anim->pad_0x14[0x84];
}

#endif
