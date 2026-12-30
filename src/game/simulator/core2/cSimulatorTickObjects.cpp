#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// Wii's name. The squared distance between two positions, in sixteenths of a tile.
static inline int SquareDist(const FTilePt &a, const FTilePt &b)
{
    int x = a.mX - b.mX;
    int y = a.mY - b.mY;
    return x * x + y * y;
}

// Runs every object's trees for one tick, from the object it stopped at. An object with this GUID
// loads its lot's data once the selected Sim is within four tiles of it. While the game is paused
// only the objects that are independent of that run. False when an object's error stopped it.
bool cSimulator::TickAllObjects()
{
    bool paused = false;
    if (IsPausedAtAll() || (GetMode() != 1 && mGlobals[10]))
        paused = true;
    if (_gd.mBuildBuyMode && !field_0xe0) {
        field_0xe0 = 1;
        NotifyBuildModeObjects(1);
    } else if (field_0xe0 && !_gd.mBuildBuyMode) {
        field_0xe0 = 0;
        NotifyBuildModeObjects(0);
    }
    cXPerson::s_nNumRoutedThisFrame = 0;
    cXPerson::s_nNumTrappedThisFrame = 0;
    int count = GetObjectModule()->GetNumObjectsOutOfLine();
    if (field_0xc4 == 0) {
        field_0x98 = 0.0f;
        field_0xc4 = 1;
    }
    for (; field_0xc4 <= count; field_0xc4++) {
        cXObject *object = GetObjectModule()->GetObjectFromID(field_0xc4);
        if (object) {
            if (*(u32 *)&object->mSelector->GetDefinition()[0xe] == 0xA09E02A9) {
                int lot = object->mAttrs[0];
                cXPerson *person = _globals.GetSelectedPerson();
                if (person && SquareDist(object->GetLocationRef(), person->GetLocationRef()) < 0x1000)
                    PreLoadLotDataset(lot);
            }
            if (GetObjectModule()->GetSimFlag(field_0xc4, ObjectModule::kSimFlagError)) {
                if (object->GetError()) {
                    object->HandleError();
                    return false;
                }
                GetObjectModule()->SetSimFlag(field_0xc4, ObjectModule::kSimFlagError, false);
            }
            if (GetObjectModule()->GetSimFlag(field_0xc4, (ObjectModule::SimFlag)1)) {
                if (!paused || GetObjectModule()->GetSimFlag(field_0xc4, ObjectModule::kSimFlagIndependent)) {
                    int idle = GetObjectModule()->GetIdleStatus(field_0xc4);
                    if (idle > 0) {
                        GetObjectModule()->SetIdleStatus(field_0xc4, idle - 1);
                    } else {
                        if (!object->Simulate(mTicks))
                            return 0;
                        if (object->GetError()) {
                            object->HandleError();
                            return 0;
                        }
                    }
                }
            }
        }
    }
    field_0xc4 = 0;
    UpdateSpeed();
    return paused ^ 1;
}
