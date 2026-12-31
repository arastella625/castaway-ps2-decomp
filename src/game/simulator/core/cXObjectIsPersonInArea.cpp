// cXObject::TryIsPersonInArea, in a file of its own for the same reason as TryFindFunctionalObject
// (cXObjectFindFunctional.cpp): the jump table from FTilePt(int) has an even number of entries.
#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"
#include "common/EVec2Length.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/cXPortal.h"

extern "C" f32 sinf(f32);
extern "C" f32 cosf(f32);

// Primitive 0x13: is a Sim at either side of a door, and facing it?
class IsPersonInAreaParam {
public:
    s16 mData; // 0x00  the operand that holds the door's ID
    s8 mScope; // 0x02
    u8 mWho;   // 0x03  0 any Sim, 1 not the primary one, 2 only the primary one,
               //       3 only the player's, and not while it acts by itself
};

// 0 for the player's Sim, else -1. Name ours.
static inline int PlayerIndex(cXPerson *person)
{
    int player = -1;
    if (person == _globals.mPlayerPerson)
        player = 0;
    return player;
}

// ObjectModule::GetNextPerson, inlined here on PS2.
static inline cXPerson *GetNextPersonInline(ObjectModule *module, u16 id)
{
    if (module->mPeople.size() == 0)
        return 0;
    if (id == 0)
        return module->mPeople[0];
    for (cXPerson **it = module->mPeople.begin(); it != module->mPeople.end(); ++it) {
        if (((cXObject *)*it)->mID == id) {
            ++it;
            if (it == module->mPeople.end())
                return 0;
            return *it;
        }
    }
    return 0;
}

// Temp 0 is how far from the middle of the two sides, in 1/16 of a tile (0x1c when it is 0). A ghost ends the search.
// BUG: the middle and the two rooms are found only for the first Sim that gets as far as the door's direction;
// after that `centre` is not set and both rooms are 0, so later Sims are measured from whatever the stack holds.
long cXObject::TryIsPersonInArea(StackElem *elem, XPrimParam *primParam)
{
    IsPersonInAreaParam *param = (IsPersonInAreaParam *)primParam;
    u16 range = mTemps[0];
    if (range == 0)
        range = 0x1c;
    s16 id;
    if (InterpValue(param->mScope, param->mData, 0, 0, &id, 0) == -1)
        return -1;
    cXObject *object = GetObjectModule()->GetObjectFromIDInline(id);
    if (!object)
        return -1;
    if (object->GetType() != 8)
        return 0;

    EVec2 facing;
    EVec2 offset;
    int haveFacing = 0;
    u16 last = 0;
    cXPerson *person;
    do {
        person = GetNextPersonInline(GetObjectModule(), last);
        if (!person)
            break;
        last = person->GetID();
        if (person->IsGhost()) {
            person = 0;
            break;
        }
        switch (param->mWho) {
        case 0:
            break;
        case 1:
            if (person->IsPrimarySim(0))
                person = 0;
            break;
        case 2:
            if (!person->IsPrimarySim(0))
                person = 0;
            break;
        case 3:
        {
            int player = PlayerIndex(person);
            if (player == 0) {
                InteractorModule::DirectInteractor *interactor =
                    (InteractorModule::DirectInteractor *)InteractorModule::InteractorManager::GetSingleton()
                        ->GetPlayerInteractor(player, 0);
                if (!interactor)
                    person = 0;
                else if (interactor->mAutonomous)
                    person = 0;
            } else
                person = 0;
            break;
        }
        }
        if (person) {
            EVec2 centre;
            s16 room = 0;
            s16 otherRoom = 0;
            if (!haveFacing) {
                cXPortal *portal = object->GetPortal();
                if (!portal)
                    return 0;
                cXObject *other = portal->GetOtherSide();
                if (!other)
                    return 0;
                centre.x = (object->GetLocationRef().mX + other->GetLocationRef().mX) >> 1;
                centre.y = (object->GetLocationRef().mY + other->GetLocationRef().mY) >> 1;
                room = portal->GetRoom();
                otherRoom = other->GetRoom();
            }
            if (person->GetRoom() != room && person->GetRoom() != otherRoom)
                person = 0;
            else {
                offset.x = person->GetLocationRef().mX - centre.x;
                offset.y = person->GetLocationRef().mY - centre.y;
                f32 length = Mag(offset);
                if (length > range)
                    person = 0;
                else {
                    if (length < person->GetPersonWidth())
                        return 1;
                    if (!haveFacing) {
                        FTilePt step(object->GetData(1));
                        haveFacing = 1;
                        facing.x = step.mX * 0.0625f;
                        facing.y = step.mY * 0.0625f;
                    }
                    f32 dot = offset.x * facing.x + offset.y * facing.y;
                    dot /= length;
                    if (dot < 0.866f && dot > -0.866f) {
                        person = 0;
                        continue;
                    }
                    if (person) {
                        f32 angle = person->mAnimator->GetRealDir() + 1.5707964f;
                        EVec2 look(sinf(angle), cosf(angle));
                        f32 ahead = look.x * -offset.x + look.y * -offset.y;
                        ahead /= length;
                        if (ahead < 0.866f)
                            person = 0;
                    }
                }
            }
        }
    } while (!person);
    if (person)
        return 1;
    return 0;
}
