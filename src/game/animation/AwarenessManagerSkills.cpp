// Which clip or sprite shows what a Sim is aware of. In a file of its own for the jump tables.

#include "game/animation/AwarenessManager.h"

#include "game/animation/SAnimator2Inlines.h"
#include "game/simulator/core/IconGroup.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// The balloon for a memory over the Sim's head, until MemoryAwarenessClearAction ends it.
void AwarenessManager::StartMemoryAwarenessSprite()
{
    if (!mPerson || mPerson->IsChimp() || mPerson->IsBoar())
        return;
    SpriteSlot *slot = mPerson->GetSpriteSlot(0);
    if (slot->IsActive())
        return;
    int sprite = 0;
    switch (field_0x1c) {
    case -1:
        sprite = 0;
        break;
    case 0:
        sprite = 0x387;
        break;
    case 1:
        sprite = 0x388;
        break;
    case 2:
        sprite = 0x389;
        break;
    case 3:
        sprite = 0x38a;
        break;
    case 4:
        sprite = 0x38b;
        break;
    case 5:
        sprite = 0x38c;
        break;
    case 6:
        sprite = 0x38d;
        break;
    case 7:
        sprite = 0x38e;
        break;
    }
    if (sprite) {
        slot->mPriority = 2;
        slot->Reset();
        slot->mOptions = 4;
        slot->mPopSize = 1.2f;
        slot->SetSprite(sprite, 1, false);
        slot->mBalloonSprite = IconGroup::GetBalloonSpriteID((IconGroup::BalloonType)0);
        slot->mOverlaySprite = 0;
        slot->ActivateForTicks(-1);
        mPerson->mModule->ClearIdleStatus(mPerson->mID);
    }
}

// Wii: cXPerson::IsIdling, with the state read as the short it is.
inline int IsSimIdle(cXPerson *person)
{
    int idle = 0;
    s16 state = person->mPersonData[0];
    if (state == 0 || state == 3)
        idle = 1;
    return idle;
}

inline void AwarenessManager::GetActiveMemoryCategory(cXObject *object, int &memory, int &category)
{
    category = -1;
    memory = -1;
    cXPerson *person = object->GetPerson();
    if (person) {
        memory = mPerson->GetDominantMemory(person, 6);
        if (memory == -1)
            memory = mPerson->GetDominantMemory(person, 2);
        if (memory != -1)
            category = mPerson->GetSimMemory(person, memory);
    }
}

#ifdef NON_MATCHING
// 10 of 175 words, all in the idle test: the game sign-extends the state again for its second
// comparison, and jumps over the store of 3. Tried: the state read by five accessors and as a short
// local, a switch, a helper on the value, and the three nestings of the if.
// 1 a balloon, 2 a clip over what the Sim does, 3 turning to the other Sim first, 0 nothing.
void AwarenessManager::SetMemoryAwarenessActionToTry(cXObject *object)
{
    int category = 0;
    GetActiveMemoryCategory(object, field_0x1c, category);
    if (category < 2 || field_0x1c == -1)
        return;
    switch (category) {
    default:
        field_0x20 = 0;
        break;
    case 2:
    case 3:
        field_0x20 = 1;
        break;
    case 4:
    case 5:
        if (mAnimator->shouldUseLowMotiveIdle() || mAnimator->shouldUseLowMotiveWalkInline())
            field_0x20 = 1;
        else
            field_0x20 = 2;
        break;
    case 6:
    case 7:
        if (mAnimator->shouldUseLowMotiveIdle() || mAnimator->shouldUseLowMotiveWalkInline())
            field_0x20 = 1;
        else if (mAnimator->IsRouting() || IsSimIdle(mPerson))
            field_0x20 = 3;
        else
            field_0x20 = 2;
        break;
    }
}
#endif

void AwarenessManager::getPassiveInfluenceSkillID(s8 kind, const AnimRef *&ref)
{
    int index = 0;
    switch (kind) {
    case 0:
    case 1:
        ref = 0;
        return;
    case 2:
        index = 0x141;
        break;
    case 3:
        index = 0x142;
        break;
    case 4:
        index = 0x140;
        break;
    }
    bool mirrored = false;
    GetMiscAnimRef(mPerson, index, ref, mirrored);
}

// The same clips for both actions.
void AwarenessManager::getAwarenessSkillID(int action, int index, const AnimRef *&ref)
{
    int clip = 0;
    ref = 0;
    if (action == 2) {
        switch (index) {
        case -1:
            clip = 0;
            break;
        case 0:
            clip = 0x135;
            break;
        case 1:
            clip = 0x137;
            break;
        case 2:
            clip = 0x138;
            break;
        case 3:
            clip = 0x13a;
            break;
        case 4:
            clip = 0x134;
            break;
        case 5:
            clip = 0x139;
            break;
        case 6:
            clip = 0x133;
            break;
        case 7:
            clip = 0x136;
            break;
        }
        bool mirrored = false;
        GetMiscAnimRef(mPerson, clip, ref, mirrored);
    } else if (action == 3) {
        switch (index) {
        case -1:
            clip = 0;
            break;
        case 0:
            clip = 0x135;
            break;
        case 1:
            clip = 0x137;
            break;
        case 2:
            clip = 0x138;
            break;
        case 3:
            clip = 0x13a;
            break;
        case 4:
            clip = 0x134;
            break;
        case 5:
            clip = 0x139;
            break;
        case 6:
            clip = 0x133;
            break;
        case 7:
            clip = 0x136;
            break;
        }
        bool mirrored = false;
        GetMiscAnimRef(mPerson, clip, ref, mirrored);
    }
}
