#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluenceMovable.h"
#include "game/simulator/core2/PassiveInfluenceObject.h"
#include "game/simulator/core2/PassiveInfluencePerson.h"
#include "game/simulator/core2/PassiveInfluencePortal.h"
#include "game/simulator/core2/PassiveInfluenceTarget.h"

typedef eastl::list<PassiveInfluencePerson *, eastl::allocator> PersonList;
typedef eastl::list<PassiveInfluenceObject *, eastl::allocator> ObjectList;
typedef eastl::list<PassiveInfluenceTarget *, eastl::allocator> TargetList;
typedef eastl::list<PassiveInfluenceMovable *, eastl::allocator> MovableList;
typedef eastl::list<PassiveInfluencePortal *, eastl::allocator> PortalList;
typedef eastl::pair<cXObject *, int> Applied;
typedef eastl::list<Applied, eastl::allocator> AppliedList;

#ifdef NON_MATCHING
// 36 of 333 words differ, all from the stack: the game gives the loops' temporaries the same two
// slots in every branch, and here the second and third loops get new ones, so the frame is 0x10
// larger. Three nops differ too. The slots are right in a loop that leaves with break, or that has a
// real statement before it, but both add instructions. Tried: the iterator declared outside, while
// loops, braces, do-while around the loops, the pushes and the calls, separate ifs, item declared
// first, empty statements, goto, bool.
// This list's nodes are allocated with no alignment given, as in PassiveInfluenceMap.cpp.
template <> inline eastl::ListNode<Applied> *AppliedList::DoAllocateNode()
{
    return (eastl::ListNode<Applied> *)mAllocator.allocate(sizeof(eastl::ListNode<Applied>), 0, 0);
}

// Bits 2 and 3 of the flags choose the kind of item.
int PassiveInfluenceSystem::AddObjectToMap(cXObject *object, s8 kind, s8 shape, s8 distance,
                                           s8 flags, s16 textDistance, s16 applied)
{
    if (!object || distance < 1 || shape == 5)
        return 0;
    int type = flags & 0xc;
    if (type == 0) {
        for (PersonList::iterator i = mPeople.begin(); i != mPeople.end(); i++) {
            if ((*i)->mObject == object)
                return 0;
        }
        PassiveInfluencePerson *item = new PassiveInfluencePerson;
        item->mObject = object;
        item->mKind = kind;
        item->mShape = shape;
        item->mDistance = distance;
        item->mFlags = flags;
        item->mSkillName = 0;
        mPeople.push_back(item);
        do {
            if (PassiveInfluenceMap::s_passiveInfluenceMap)
                PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(item);
        } while (0);
    } else if (type == 4) {
        for (ObjectList::iterator i = mObjects.begin(); i != mObjects.end(); i++) {
            if ((*i)->mObject == object)
                return 0;
        }
        PassiveInfluenceObject *item = new PassiveInfluenceObject;
        item->mObject = object;
        item->field_0x1b = kind;
        item->mShape = shape;
        item->mDistance = distance;
        item->mFlags = flags;
        mObjects.push_back(item);
        do {
            if (PassiveInfluenceMap::s_passiveInfluenceMap)
                PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(item);
        } while (0);
    } else if (type == 8) {
        for (MovableList::iterator i = mMovables.begin(); i != mMovables.end(); i++) {
            if ((*i)->mObject == object)
                return 0;
        }
        PassiveInfluenceMovable *item = new PassiveInfluenceMovable;
        item->mObject = object;
        item->mDistance = distance;
        item->mFlag10 = (flags & 0x10) != 0;
        mMovables.push_back(item);
    } else if (type == 0xc) {
        if (applied) {
            for (PortalList::iterator i = mPortals.begin(); i != mPortals.end(); i++) {
                if ((*i)->mObject == object) {
                    cXObject *other = GetObjectModule()->GetObjectFromID(applied);
                    if (!other)
                        return 0;
                    AppliedList::iterator j;
                    for (j = (*i)->mApplied.begin(); j != (*i)->mApplied.end(); j++) {
                        if ((*j).first == other)
                            return 1;
                    }
                    do {
                        (*i)->mApplied.push_back(Applied(other, -1));
                    } while (0);
                    return 1;
                }
            }
            return 0;
        }
        for (PortalList::iterator i = mPortals.begin(); i != mPortals.end(); i++) {
            if ((*i)->mObject == object)
                return 0;
        }
        s16 lot = 0;
        if (object->GetDef()[0x3b] > 0)
            lot = LotToLotTransition::GetTransitionEnd(object->mStaticAttrs[0]);
        if (lot == 0)
            return 0;
        PassiveInfluencePortal *item = new PassiveInfluencePortal;
        item->mObject = object;
        item->mDistanceSquared = distance * distance << 8;
        item->mLot = lot;
        if (textDistance > 0)
            item->mTextDistanceSquared = textDistance * textDistance << 8;
        else
            item->mTextDistanceSquared = 0;
        mPortals.push_back(item);
    }
    return 1;
}
#endif

int PassiveInfluenceSystem::RemoveObjectFromMap(cXObject *object)
{
    PersonList::iterator person;
    for (person = mPeople.begin(); person != mPeople.end(); person++) {
        if ((*person)->mObject == object)
            break;
    }
    if (person != mPeople.end()) {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*person);
        PassiveInfluencePerson *item = *person;
        mPeople.erase(person);
        delete item;
    }
    ObjectList::iterator i;
    for (i = mObjects.begin(); i != mObjects.end(); i++) {
        if ((*i)->mObject == object)
            break;
    }
    if (i != mObjects.end()) {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*i);
        PassiveInfluenceObject *item = *i;
        mObjects.erase(i);
        delete item;
    }
    MovableList::iterator movable;
    for (movable = mMovables.begin(); movable != mMovables.end(); movable++) {
        if ((*movable)->mObject == object)
            break;
    }
    if (movable != mMovables.end()) {
        PassiveInfluenceMovable *item = *movable;
        mMovables.erase(movable);
        delete item;
    }
    PortalList::iterator portal;
    for (portal = mPortals.begin(); portal != mPortals.end(); portal++) {
        if ((*portal)->mObject == object)
            break;
    }
    if (portal != mPortals.end()) {
        PassiveInfluencePortal *item = *portal;
        if (PassiveInfluencePortal::lotToDisplayTextFor == (*portal)->mLot)
            PassiveInfluencePortal::lotToDisplayTextFor = 0;
        mPortals.erase(portal);
        delete item;
    }
    return 1;
}

// An object of three types becomes a target when it enters the world, and stops being one when it
// leaves it.
void PassiveInfluenceSystem::MoveObjectInWorld(cXObject *object)
{
    PersonList::iterator person;
    for (person = mPeople.begin(); person != mPeople.end(); person++) {
        if ((*person)->mObject == object)
            break;
    }
    if (person != mPeople.end()) {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*person);
        PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(*person);
    }
    ObjectList::iterator i;
    for (i = mObjects.begin(); i != mObjects.end(); i++) {
        if ((*i)->mObject == object)
            break;
    }
    if (i != mObjects.end()) {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*i);
        PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(*i);
    }
    TargetList::iterator target;
    for (target = mTargets.begin(); target != mTargets.end(); target++) {
        if ((*target)->mObject == object)
            break;
    }
    if (target != mTargets.end()) {
        if (object->IsInWorldOutOfLine()) {
            do {
                PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
                empty.swap((*target)->mTileVector);
            } while (0);
            PassiveInfluenceMap::s_passiveInfluenceMap->CalculateTargetArea(*target);
        } else {
            TargetList::iterator old(target);
            target++;
            PassiveInfluenceTarget *item = *old;
            mTargets.erase(old);
            delete item;
        }
    } else if (object->IsInWorldOutOfLine() == 1) {
        s16 type = object->GetDef()[5];
        if (type == 0x2b || type == 0x1b || type == 0x3e) {
            PassiveInfluenceTarget *item = new PassiveInfluenceTarget;
            item->mObject = object;
            item->field_0x18 = type;
            PassiveInfluenceMap::s_passiveInfluenceMap->CalculateTargetArea(item);
            mTargets.push_back(item);
        }
    }
}
