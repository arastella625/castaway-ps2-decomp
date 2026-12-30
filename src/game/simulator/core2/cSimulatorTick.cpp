#include "common/ERQuickdata.h"
#include "engine/utility/EController.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/utility/Random.h"

// The objects run on the simulator's own random seed, kept apart from the rest of the game's.
bool cSimulator::SimulateOneTick()
{
    u32 seed = GetSRandSeed();
    SetSRandSeed(field_0xbc);
    bool ticked = TickAllObjects();
    field_0xbc = GetSRandSeed();
    SetSRandSeed(seed);
    bool timeOfDay = false;
    bool lotData = false;
    if (ticked) {
        mTicks++;
        UpdateGameTime(2, timeOfDay, lotData);
    }
    GetSimulator()->mPassiveInfluence->CheckObjects(1);
    PlanManager::GetInstanceInline()->Update();
    if (GetObjectModule()->PostSim(!ticked))
        field_0xa0 = 0;
    CheckForGameTimeChangeThresholds(timeOfDay, lotData);
    return ticked;
}

// A listener's command, if the player pressed it: the object's tree for it runs with the
// packet's input. A packet whose object is gone is marked to go too.
void cSimulator::CheckForEvent(ListenPacket &packet)
{
    if (packet.mOn) {
        EController *controller = GetPlayersController();
        if (controller && mListenerFilter) {
            if (controller->GetCmdPressed(packet.mCommand, mListenerFilter)) {
                cXObject *object = GetObjectModule()->GetObjectFromID(packet.mListenerID);
                if (!object) {
                    packet.mRemoved = true;
                } else {
                    object->mSelector->GetFnTable()->HasFunction(0x21);
                    s16 params[4];
                    params[0] = packet.mInput;
                    mDispatching = true;
                    object->RunTree((ObjEntryPoint)0x21, packet.mSimID, params);
                    mDispatching = false;
                }
            }
        }
    }
}

// Wii: cSimulator::Init.
void cSimulator::Init()
{
    for (int i = 0; i < 0x30; i++)
        mGlobals[i] = 0;
    mLotValue = 0x2134;
    mArchValue = 0;
    mObjectsValue = 0;
    field_0xd4 = 0;
    field_0xd8 = 0;
    mGlobals[0x10] = 2;
    field_0xc4 = 0;
    mTicks = 0;
    mFunds = 0;
    SetGameTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
                GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);
    mGlobals[0x12] = -1;
    mGlobals[0xf] = _quickdataman.GetCurrentLanguage();
    mGlobals[0x11] = 1;
    mGlobals[0x27] = -1;
    mGlobals[0xc] = 2;
    field_0xbc = GetSRandSeed();
    mGlobals[0x10] = 0;
    UpdateSpeed();
    field_0xa0 = 0;
    mGlobals[0x14] = 3;
    mPassiveInfluence = new PassiveInfluenceSystem;
    mDispatching = false;
    mListenSimID = 0;
    mListeningForInput = 0;
    mListenCount = 0;
    mListenerFilter = 0;
    mFilterStopped = 0;
    cXObject::overrideDialogReturnCode = 4;
}
