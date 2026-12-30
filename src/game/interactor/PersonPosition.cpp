#include "game/interactor/InteractorManager.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

// A whole tile. GetPersonPosition calls the three members that CTilePt.h has inline, so this
// file declares the class without their bodies.
class CTilePt {
public:
    s8 mX;     // 0x00
    s8 mY;     // 0x01
    s8 mLevel; // 0x02

    CTilePt(const CTilePt &other);
    ~CTilePt();               // 0x248BE0
    EVec3 GetEVec3M() const;  // 0x248A48
};

// Where a Sim stands, from its animation: bone 2, raised to bone 3 with `highest`, or on the
// ground. While the animation has no position yet it is the Sim's tile.
void InteractorModule::GetPersonPosition(EVec3 *pos, const cXPerson *person, bool ground, bool highest)
{
    if (!person)
        return;
    SAnimator2 *animator = (SAnimator2 *)person->mAnimator;
    if (animator) {
        animator->GetBonePos((SAnimator::BoneIdx)2, *pos);
        if (ground) {
            pos->z = 0.0f;
        } else {
            EVec3 other;
            animator->GetBonePos((SAnimator::BoneIdx)3, other);
            if (highest && pos->z < other.z)
                pos->z = other.z;
        }
    }
    if (!animator || pos->x * pos->x + pos->y * pos->y + pos->z * pos->z < 0.5f) {
        *pos = person->GetCTilePt().GetEVec3M();
        if (ground) {
            pos->z = 0.0f;
        } else {
            EVec3 other;
            animator->GetBonePos((SAnimator::BoneIdx)2, other);
            pos->z = other.z;
        }
    }
}
