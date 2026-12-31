#include "common/StringFunctions.h"
#include "engine/core/EApp.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/cXPortal.h"
#include "game/statemachine/ELiveMode.h"

int ObjectModule::AddObject(cXObject *object, s16 id, bool atEnd)
{
    if (id == 0) {
        for (id = _pApp->mGameState == 2 ? 0x401 : 1; (u16)id <= mObjects.size(); id++) {
            if (!mObjects[id - 1])
                break;
        }
    }
    if (id <= 0)
        return 0;
    if (id == 0x3fff) {
        for (id = 0x4000; id < 0x400f; id++) {
            if (!mSpecialObjects[id - 0x4000])
                break;
        }
    } else {
        while (mObjects.size() < (u16)id) {
            mObjects.push_back(0);
            mSimFlags.push_back(0);
        }
        if (mObjects[id - 1]) {
            char message[0x100];
            Sprintf(message, "overwriting object [id %d] %s with object %s.\n", id,
                    mObjects[id - 1]->mSelector->mName, object->mSelector->mName);
            message[0xff] = 0;
            return 0;
        }
    }
    if (id >= 0x4000 && id < 0x4010) {
        mSpecialObjects[id - 0x4000] = object;
    } else {
        mObjects[id - 1] = object;
        mSimFlags[id - 1] = 0xffff;
    }
    object->mID = id;
    if (atEnd) {
        if (!mLast) {
            mLast = object;
            mFirst = object;
        } else {
            mLast->mNext = object;
            mLast = object;
        }
    } else {
        object->mNext = mFirst;
        mFirst = object;
        if (!mLast)
            mLast = object;
    }
    cXPerson *person = object->GetPerson();
    if (person)
        mPeople.push_back(person);
    cXPortal *portal = object->GetPortal();
    if (portal && (s16)portal->mSelector->GetFnTable()->HasFunction(0xf))
        mPortals.push_back(portal);
    if (_gd.mLoadInfo && !_gd.mLoadInfo->field_0x20)
        GetMemoryMeterWin(&_gd)->PollMemoryLevels();
    return id;
}
