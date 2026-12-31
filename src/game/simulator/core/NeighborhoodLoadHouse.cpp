#include "game/simulator/core/Neighborhood.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
#include "game/GameData.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

// 0x205D20. Wii: LoadHouse. Loads the lot's file into the house, sets the clock for the kind of
// transition, and gives the house its family: the player's (1), or the one selected in the menus.
// mHouses becomes every other lot, and a Sim who belongs to no family and to another lot goes.
// The locals stand at the top: the compiler orders the addresses it saves on the stack by a hash of
// their variables' numbers, and with the locals further down two of them trade places.
int Neighborhood::LoadHouse(NghResFile *file, int lot, Globs::TransitionType type)
{
    s16 year, month, day, hour, minute, second;
    int version, transition, result, count, funds, i;
    u32 other;
    Family *family, *selected;
    cXPerson *person;
    bool kill;
    cSimulator *sim = GetSimulator();
    file->AreHouseContentsLoaded(lot);
    do {
        eastl::vector<int, eastl::allocator> empty(eastl::allocator("Neighborhood"));
        empty.swap(mHouses);
    } while (0);
    House *house = GetHouse();
    ObjectModule *module = GetObjectModule();
    house->mFamily = GetFamilyInline(0);
    file->SetCurrentHouse(lot);
    year = GameTime::GameStartYear;
    month = GameTime::GameStartMonth;
    day = GameTime::GameStartDay;
    hour = GameTime::GameStartHour;
    minute = GameTime::GameStartMinute;
    second = GameTime::GameStartSecond;
    transition = _globals.mTransitionType;
    switch (transition) {
    case 0:
    case 1:
    case 2:
    case 5:
        break;
    case 4: {
        GameTime time((const GameTime &)GetNeighborhood()->mLastTransitionTime);
        time.GetTimeParts(year, month, day, hour, minute, second);
        break;
    }
    case 3:
    case 6:
    default:
        year = sim->GetGlobal(8);
        month = sim->GetGlobal(7);
        day = sim->GetGlobal(1);
        hour = sim->GetGlobal(0);
        minute = sim->GetGlobal(5);
        second = sim->GetGlobal(6);
        break;
    }
    result = house->LoadFile(file, &version);
    switch (transition) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        sim->SetGameTime(year, month, day, hour, minute, second);
        break;
    case 0:
    case 2:
        break;
    }
    LotManager::Instance()->SetTimeSinceLastLotExit();
    ERShader::InitDayNightShaders(sim->GetGlobal(0), sim->GetGlobal(5));
    if (result == 0) {
        mCurrentHouse = lot;
        family = GetNeighborhood()->GetFamilyInline(1);
        if (!family)
            family = GetNeighborhood()->GetFamilyInline(_gd.GetSelectedFamily());
        if (!family || !lot)
            family = GetFamilyInline(0);
        house->mFamily = family;
        sim->SetGlobal(9, 1);
        sim->SetGlobal(10, lot);
        if (!lot)
            module->KillAllObjects();
        if (lot) {
            for (other = 1; other < 10; other++) {
                if (other != (u32)lot)
                    mHouses.push_back(other);
            }
            if (mHouses.size() > 1)
                eastl::sort(mHouses.begin(), mHouses.end(), compareHouses);
        }
        module->PostLoad(file, version, type);
    restart:
        count = module->GetNumPeople();
        for (i = 0; i < count; i++) {
            person = module->GetPeople(i);
            if (person->GetSelector()->FromUserObject()) {
                kill = false;
                if (person->GetNeighbor()->GetNeighborPersonData(0x28) == 0 &&
                    person->GetNeighbor()->GetNeighborPersonData(0x29) != mCurrentHouse)
                    kill = true;
                if (kill) {
                    module->KillObject(person->GetID());
                    goto restart;
                }
            }
        }
        selected = GetFamilyInline(_gd.GetSelectedFamily());
        funds = 0;
        if (selected) {
            funds = selected->GetFunds();
            if (selected->GetHouseNumber() != lot || selected->GetJustMovedIn()) {
                if (_gd.IsAuthorMode())
                    selected->CreateFamilyInLot();
                selected->SetJustMovedIn(false);
            }
        }
        sim->SetFunds(funds);
        UpdateInstanceVisitorTypes();
        GlobalDispatchInline(0x90, 0);
    }
    return result;
}
