#include "common/EGlobal.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluenceMovable.h"
#include "game/simulator/core2/PassiveInfluenceObject.h"
#include "game/simulator/core2/PassiveInfluencePerson.h"
#include "game/simulator/core2/PassiveInfluencePortal.h"
#include "game/simulator/core2/PassiveInfluenceTarget.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/cXPerson.h"

extern f32 _dt; // 0x49FDC4
#define ABS(x) ((x) >= 0.0f ? (x) : -(x))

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
        item->mTextRadiusSquared = distance * distance << 8;
        item->mLot = lot;
        if (textDistance > 0)
            item->mTriggerRadiusSquared = textDistance * textDistance << 8;
        else
            item->mTriggerRadiusSquared = 0;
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

#ifdef NON_MATCHING
// 29 of 688 words differ, all of them registers in the first half: from the search of mApplied (0x1A16F0) to
// the bounds check of the tile (0x1A193C) the game's temporaries come one place earlier in the order a2, v1, a0,
// a1. The second half and every instruction agree. Tried, with no gain: the search as a while, with the iterator
// initialised or through a reference; both radii in either order; every test with its operands swapped;
// GetListForTile written out in three ways; the pair as a variable; the four loops sharing a counter. What
// helped: a variable for the item that ShouldItemAffectPerson gets (48 to 29 words).
// BUG: with a movable influence somewhere and a tile off the map, `items` is null and its size is read.
PassiveInfluencePerson *PassiveInfluenceSystem::NotifySimulator(cXPerson *person, int x, int y)
{
    if (mPortals.size() != 0) {
        bool shown = false;
        for (PortalList::iterator i = mPortals.begin(); i != mPortals.end(); ++i) {
            PassiveInfluencePortal *portal = *i;
            cXObject *object = portal->GetObject();
            if (!object)
                continue;
            if (person->GetData(0x22) != 0)
                continue;
            if (object->GetData(0x22) != 0 && object->GetRoom() != person->GetRoom())
                continue;
            FTilePt where = person->GetLocationRef();
            int distance = where.SquareDist(object->GetLocationRef());
            int trigger = portal->mTriggerRadiusSquared;
            int text = portal->mTextRadiusSquared;
            AppliedList::iterator done;
            for (done = portal->mApplied.begin(); done != portal->mApplied.end(); done++) {
                if ((*done).first == person)
                    break;
            }
            if (done != portal->mApplied.end()) {
                if (distance <= text || distance <= trigger)
                    continue;
                portal->mApplied.erase(done);
            }
            if (trigger > 0 && distance <= trigger) {
                int ticks = 0;
                if (object->RunTree((ObjEntryPoint)0xd, person->GetID(), 0) == 1) {
                    if (!person->IsInWorldOutOfLine())
                        return 0;
                    ticks = object->GetTemp0();
                    if (ticks != 0) {
                        portal->mApplied.push_back(Applied(person, ticks));
                        if (_globals.mPlayerPerson && _globals.mPlayerPerson == person)
                            PassiveInfluencePortal::lotToDisplayTextFor = 0;
                        continue;
                    }
                }
            }
            if (person == _globals.mPlayerPerson && !shown) {
                if (distance <= text) {
                    if (portal->mLot != PassiveInfluencePortal::lotToDisplayTextFor) {
                        PassiveInfluencePortal::lotToDisplayTextFor = portal->mLot;
                        shown = true;
                    }
                } else if (PassiveInfluencePortal::lotToDisplayTextFor == portal->mLot)
                    PassiveInfluencePortal::lotToDisplayTextFor = 0;
            }
        }
    }
    if (_globals.mDisablePassiveInfluence == true)
        return 0;
    PassiveInfluenceMap::ItemVector *items = PassiveInfluenceMap::s_passiveInfluenceMap->GetListForTile(x, y);
    if ((!items || items->size() == 0) && mMovables.size() == 0)
        return 0;

    int counts[16];
    f32 deltas[16];
    f32 highest[16];
    f32 lowest[16];
    for (int i = 0; i < 16; i++) {
        counts[i] = 0;
        deltas[i] = 0.0f;
        highest[i] = 0.0f;
        lowest[i] = 0.0f;
    }
    f32 most = 0.0f;
    PassiveInfluencePerson *best = 0;
    for (u32 i = 0; i < items->size(); i++) {
        if (_globals.mDisablePIAllButMFJH)
            continue;
        PassiveInfluenceItem *each = (*items)[i];
        if (!ShouldItemAffectPerson(each, person))
            continue;
        PassiveInfluencePerson *item = (PassiveInfluencePerson *)(*items)[i];
        int count = item->mMotives.size();
        for (int j = 0; j < count; j++) {
            if (!item->mMotives[j].ShouldMotiveBeApplied(person))
                continue;
            int motive = item->mMotives[j].mMotive;
            counts[motive]++;
            deltas[motive] += item->mMotives[j].mDelta;
            if (ABS(item->mMotives[j].mDelta) > most) {
                most = ABS(item->mMotives[j].mDelta);
                best = item;
            }
            if (item->mMotives[j].mDelta > 0.0f) {
                if (highest[motive] < item->mMotives[j].mLimit)
                    highest[motive] = item->mMotives[j].mLimit;
            } else {
                if (lowest[motive] > item->mMotives[j].mLimit)
                    lowest[motive] = item->mMotives[j].mLimit;
            }
        }
    }
    if (person->GetPersonData(10) != 0)
        return best;
    for (MovableList::iterator i = mMovables.begin(); i != mMovables.end(); ++i) {
        PassiveInfluenceMovable *movable = *i;
        cXObject *object = movable->GetObject();
        if (!object)
            continue;
        if (person->GetData(0x22) != 0)
            continue;
        if (object->GetData(0x22) != 0)
            continue;
        if (object->GetRoom() != person->GetRoom())
            continue;
        FTilePt where = person->GetLocationRef();
        int distance = where.SquareDist(object->GetLocationRef());
        if (distance > movable->mDistance * (movable->mDistance << 8))
            continue;
        int count = movable->mMotives.size();
        for (int j = 0; j < count; j++) {
            if (!movable->mMotives[j].ShouldMotiveBeApplied(person))
                continue;
            int motive = movable->mMotives[j].mMotive;
            if (movable->mFlag10 && object->GetPerson() && !_globals.mDisablePIMFJH) {
                cXPerson *other = object->GetPerson();
                Neighbor *neighbor = other->mNeighbor;
                if (neighbor->GetRelations()->GetArraySize(person->GetNeighborID()) <= 0)
                    continue;
                f32 mood = other->GetMotive(3) * 0.01f;
                f32 liking = neighbor->GetRelations()->GetValue(person->GetNeighborID(), 0) * 0.01f;
                if (liking > 0.0f && mood > 0.0f) {
                    f32 delta = movable->mMotives[j].mDelta * mood * liking;
                    counts[motive]++;
                    deltas[motive] += delta;
                    if (delta > 0.0f) {
                        if (highest[motive] < movable->mMotives[j].mLimit)
                            highest[motive] = movable->mMotives[j].mLimit;
                    } else {
                        if (lowest[motive] > movable->mMotives[j].mLimit)
                            lowest[motive] = movable->mMotives[j].mLimit;
                    }
                }
            } else if (!_globals.mDisablePIAllButMFJH) {
                counts[motive]++;
                deltas[motive] += movable->mMotives[j].mDelta;
                if (movable->mMotives[j].mDelta > 0.0f) {
                    if (highest[motive] < movable->mMotives[j].mLimit)
                        highest[motive] = movable->mMotives[j].mLimit;
                } else {
                    if (lowest[motive] > movable->mMotives[j].mLimit)
                        lowest[motive] = movable->mMotives[j].mLimit;
                }
            }
        }
    }
    for (int i = 0; i < 16; i++) {
        if (counts[i] == 0)
            continue;
        f32 value = person->GetMotive(i);
        deltas[i] /= counts[i];
        deltas[i] = deltas[i] * 30.03003f * (_dt * gSimulator->GetSpeedMultiplier());
        if (deltas[i] > 0.0f) {
            if (value + deltas[i] < highest[i]) {
                value = value + deltas[i];
                if (value > highest[i])
                    value = highest[i];
            }
        } else {
            if (value + deltas[i] > lowest[i]) {
                value = value + deltas[i];
                if (value < lowest[i])
                    value = lowest[i];
            }
        }
        person->SetMotive(i, value);
    }
    return best;
}
#endif
