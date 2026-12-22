#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/manager/EDatasetManager.h"
#include "game/Weather.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/core2/cXPerson.h"

cSimulator::cSimulator()
    : mListeners(eastl::allocator()), field_0x98(0.0f), mTicks(0), field_0xa0(0.0f), mTrueDt(-1.0f),
      mPassiveInfluence(0), mLotValue(0x2134), mArchValue(0), mObjectsValue(0), mFunds(0),
      field_0xbc(0), mLotDataset(0), field_0xc4(0), field_0xc8(0), field_0xd0(0), field_0xd4(0),
      field_0xd8(0), field_0xdc(0), field_0xe0(0)
{
    mGlobals[0x11] = 1;
    SetMode(0);
}

cSimulator::~cSimulator()
{
    delete mPassiveInfluence;
    mPassiveInfluence = 0;
}

// The inline in Lot.h with its last test the other way round, which is this copy's block order.
// UpdateSpeed needs the one in Lot.h. It matches through an inline only.
static inline bool PausedAtAll(const cSimulator *simulator)
{
    if (simulator->field_0xd0)
        return true;
    if (!simulator->field_0xd8)
        return simulator->mGlobals[0x11] != 0;
    return true;
}
bool cSimulator::IsPausedAtAllOutOfLine() const { return PausedAtAll(this); }

void cSimulator::Resume()
{
    if (IsPausedAtAllOutOfLine()) {
        field_0xa0 = 0.0f;
        ApplyInitalObjectDepreciation();
    }
    mGlobals[0x11] &= ~1;
    UpdateSpeed();
}

void cSimulator::CheckForGameTimeChangeThresholds(bool timeOfDay, bool lotData)
{
    if (lotData)
        GetHouse()->ComputeAndStoreLotData();
    if (timeOfDay) {
        int before = GetTimeOfDay();
        int now = ComputeTimeOfDay();
        if (now != before) {
            mGlobals[4] = now;
            GlobalDispatch(0x88, 0);
        }
    }
}

// Global 0x29 set stops it. The comparison lets one ID past the count through.
void cSimulator::ApplyInitalObjectDepreciation()
{
    if (GetGlobal(0x29) == 0) {
        ObjectModule *module = GetObjectModule();
        if (module) {
            for (int i = 0; i <= module->GetNumObjectsOutOfLine(); i++) {
                cXObject *object = module->GetObjectFromID(i);
                if (object && object->GetData(0x29) >= object->GetDef()[0x12])
                    object->ApplyDepreciation();
            }
        }
    }
}

// The three datasets of a lot's house. A new lot's replace the ones held.
void cSimulator::PreLoadLotDataset(int lot)
{
    if (lot != 0 && lot != mLotDataset) {
        if (mLotDataset)
            PostDelRefLotDataset();
        mLotDataset = lot;
        char name[64];
        Sprintf(name, "housepre%02d", lot);
        _datasetman.AddRefAsync(name);
        Sprintf(name, "housepre%02db", mLotDataset);
        _datasetman.AddRefAsync(name);
        Sprintf(name, "housepre%02dc", mLotDataset);
        _datasetman.AddRefAsync(name);
    }
}

void cSimulator::PostDelRefLotDataset()
{
    if (mLotDataset) {
        char name[64];
        Sprintf(name, "housepre%02d", mLotDataset);
        _datasetman.DelRefAsync(name, 0);
        Sprintf(name, "housepre%02db", mLotDataset);
        _datasetman.DelRefAsync(name, 0);
        Sprintf(name, "housepre%02dc", mLotDataset);
        _datasetman.DelRefAsync(name, 0);
        mLotDataset = 0;
    }
}

void cSimulator::UpdateSpeed()
{
    if (GetSimulator()->IsPausedAtAll() || GetSimulator()->IsStopped())
        field_0x98 = 0.0f;
    else
        field_0x98 = TranslateSpeedToFloat((SimSpeed)mGlobals[0x10]);
}

void cSimulator::SetGameTime(s16 year, s16 month, s16 day, s16 hour, s16 minute, s16 second)
{
    mGlobals[8] = year;
    mGlobals[7] = month;
    mGlobals[1] = day;
    mGlobals[0] = hour;
    mGlobals[5] = minute;
    mGlobals[6] = second;
    mGameTime = GameTime::Now();
    mGlobals[4] = ComputeTimeOfDay();
}

void cSimulator::SetGameTime(GameTime time)
{
    time.GetTimeParts(mGlobals[8], mGlobals[7], mGlobals[1], mGlobals[0], mGlobals[5], mGlobals[6]);
    mGameTime = GameTime::Now();
    mGlobals[4] = ComputeTimeOfDay();
}

// Wii: SetPersonData(0x23, 1), which PS2 inlines.
void cSimulator::NotifySimOfCancel()
{
    cXPerson *person = _globals.GetSelectedPerson();
    if (person)
        person->mPersonData[0x23] = 1;
}

void cSimulator::ApplyGlobalDamage(const Weather::DamageEvent &event)
{
    if (!_globals.mIgnoreDamage) {
        ObjectModule *module = GetObjectModule();
        if (module) {
            for (cXObject *object = module->GetFirst(); object; object = object->GetNext())
                object->ApplyDamage(event, 1);
        }
    }
}

// Entry point 0x22 is offered the build mode's new state.
void cSimulator::NotifyBuildModeObjects(int mode)
{
    s16 param = mode;
    ObjectModule *module = GetObjectModule();
    if (module) {
        for (cXObject *object = module->GetFirst(); object; object = object->GetNext()) {
            if ((s16)object->mSelector->GetFnTable()->HasFunction((ObjEntryPoint)0x22))
                object->RunTree((ObjEntryPoint)0x22, 0, &param);
        }
    }
}

extern bool bSkipATimeAdvance; // 0x49240C  Wii's name

// The clock is globals 0 (hour), 5 (minute) and 6 (second), the date 1 (day), 7 (month) and 8
// (year). Global 0x1c counts days without wrapping, and 0x1d becomes the last day of the month
// when a month ends.
void cSimulator::UpdateGameTime(s16 seconds, bool &newHour, bool &newDay)
{
    if (!bSkipATimeAdvance)
        mGlobals[6] += seconds;
    else
        bSkipATimeAdvance = false;
    if (mGlobals[6] >= GameTime::SecondsInAMinute) {
        mGlobals[6] -= GameTime::SecondsInAMinute;
        mGlobals[5]++;
        if (mGlobals[5] >= GameTime::MinutesInAnHour) {
            mGlobals[5] -= GameTime::MinutesInAnHour;
            mGlobals[0]++;
            newHour = true;
            if (mGlobals[0] >= GameTime::HoursInADay) {
                mGlobals[0] -= GameTime::HoursInADay;
                mGlobals[0x1c]++;
                mGlobals[1]++;
                newDay = true;
                GetObjectModule()->DayChanged();
                if (mGlobals[1] > GameTime::DaysInAMonth) {
                    mGlobals[1] = 1;
                    mGlobals[7]++;
                    if (mGlobals[7] > GameTime::MonthsInAYear) {
                        mGlobals[7] = 1;
                        mGlobals[8]++;
                    }
                    mGlobals[0x1d] = GameTime::DaysInAMonth;
                }
            }
        }
    }
    mGameTime.SetToCurrentTime();
}
