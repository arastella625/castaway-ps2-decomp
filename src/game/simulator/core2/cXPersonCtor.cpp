// cXPerson's constructor and destructor. The queue's actions are built out of line.
#define INTERACTION_CTOR_DECLARE_ONLY
#include "game/simulator/core2/cXPerson.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/ISimInstance.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/CCollisionGrid.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"

extern int g_CollisionBucketSize; // 0x49249C
extern int g_CollisionGridSize;   // 0x4924A0

// Wii: cXObject::GetID, the same.
static inline s16 GetIDInline(const cXObject *object)
{
    return object->mID;
}

// Wii: ObjSelector::GetGUID, inlined here on PS2.
static inline int GetGUIDInline(const ObjSelector *selector)
{
    return *(int *)&selector->GetDefinition()[0xe];
}

cXPerson::cXPerson(ObjSelector *selector, ObjectModule *module)
    : cXObject(selector, module), mMotiveIncs(eastl::allocator()),
      mObjectRecords(eastl::allocator()), mScored(eastl::allocator()), mPath(eastl::allocator()),
      field_0x5ac(eastl::allocator()), mRoutes(eastl::allocator())
{
    mPerson = this;
    selector->mSimulatorPerson = this;
    mNeighbor = 0;
    mMotives.SetPerson(this);
    field_0x214 = 0;
    mMotiveCurves = 0;
    field_0x218 = 0;
    memset(mPersonData, 0, sizeof(mPersonData));
    mAnimator = 0;
    mCurrentRoom = 0xfffb;
    field_0x594 = 0;
    field_0x598 = 0;
    field_0x538 = 0;
    mIgnoredObject = 0;
    mInRoutingQueue = 0;
    field_0x5ec = 0;
    if (!m_sCollisionGrid)
        GetStaticCollisionGrid();
    if (!m_sCollisionGrid->mInitialized)
        m_sCollisionGrid->Initialize(g_CollisionBucketSize, g_CollisionGridSize);
}

// The two IDs go through 16-bit steps that leave no code. They still count: GCC orders the member
// addresses it saves by a hash of half the instruction count, and that sets their stack slots.
cXPerson::~cXPerson()
{
    RemoveAllFromRoutingQueue(this);
    RemoveAllFromTrappedQueue(this);
    cXPerson *person = GetObjectModule()->GetNextPerson(0);
    while (person) {
        if (((SAnimator2 *)person->mAnimator)->GetAwareOfObject() == this)
            ((SAnimator2 *)person->mAnimator)->ClearAwareOfObject(this);
        s16 id = GetIDInline(person);
        person = GetObjectModule()->GetNextPerson(id);
    }

    // The neighbour goes to another Sim of the same type, if there is one.
    int neighborID = GetPersonData(0xc);
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID((s16)neighborID);
    if (neighbor->mPerson == this) {
        cXPerson *other = 0;
        for (int i = 0; i < GetObjectModule()->GetNumPeople(); i++) {
            cXPerson *candidate = GetObjectModule()->GetPeople(i);
            if (candidate != this
                && GetGUIDInline(candidate->mSelector) == neighbor->GetGUID())
                other = candidate;
        }
        SetNeighbor(neighbor);
        neighbor->mPerson = other;
    }

    if (mAnimator)
        delete (SAnimator2 *)mAnimator;
    Globs::pEORGlobals->DestroyInstance(&mISimInstance);
    mISimInstance = 0;
    Globs::pEORGlobals->FreeSpriteRenderer(this);
    delete (MotiveEffects *)mMotiveCurves;
    if (mSelector && mSelector->mSimulatorPerson == this)
        mSelector->mSimulatorPerson = 0;
}
