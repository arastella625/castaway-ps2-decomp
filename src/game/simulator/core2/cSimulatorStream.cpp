#include "common/ERQuickdata.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/utility/Random.h"

// Wii: ReconBuffer::ReconInt. PS2 inlines it here; the function itself is at 0x1DF0D0.
static inline void ReconInt(ReconBuffer *buffer, int *values, int count)
{
    buffer->Recon32(values, count);
}

// The simulator's part of a lot file: its globals, clock, funds, values and random seed. Words
// that nothing reads any more, by version, are stepped over. The pause flags, global 0x27 and
// the play mode keep what they had before the load.
void cSimulator::DoStream(ReconBuffer *buffer, int version)
{
    field_0x98 = 0.0f;
    field_0xd0 = 1;
    s16 pauseFlags = mGlobals[0x11];
    s16 global27 = mGlobals[0x27];
    s16 global19 = mGlobals[0x19];
    buffer->Recon16(mGlobals, 0x30);
    if (buffer->IsReading()) {
        if (mGlobals[8] == 1997) {
            mGlobals[8] = GameTime::GameStartYear;
            mGlobals[7] = GameTime::GameStartMonth;
            mGlobals[1] = GameTime::GameStartDay;
            mGlobals[0] = GameTime::GameStartHour;
            mGlobals[5] = GameTime::GameStartMinute;
            mGlobals[6] = GameTime::GameStartSecond;
        }
        mGameTime = GameTime::Now();
    }
    if (buffer->IsReading()) {
        mGlobals[0x27] = global27;
        mGlobals[0x11] = (pauseFlags & 2) | 1;
    }
    mGlobals[0x19] = global19;
    mGlobals[0xf] = _quickdataman.GetCurrentLanguage();
    mGlobals[0xc] = 2;
    buffer->Recon32(&mTicks, 1);
    if (buffer->IsReading())
        mTicks = 1;
    s16 count = field_0xc4;
    buffer->Recon16(&count, 1);
    field_0xc4 = count;
    SetFunds(mFunds);
    buffer->Recon32(&mFunds, 1);
    if (version >= 101) {
        int unused = 0; // a word that newer files have
        buffer->Recon32(&unused, 1);
    }
    buffer->Recon32((int *)&field_0xbc, 1);
    int seed = GetSRandSeed();
    buffer->Recon32(&seed, 1);
    SetSRandSeed(seed);
    if (version < 101) {
        int unused = 0;
        buffer->Recon32(&unused, 1);
    }
    ReconInt(buffer, &mLotValue, 1);
    ReconInt(buffer, &mObjectsValue, 1);
    ReconInt(buffer, &mArchValue, 1);
    mGlobals[0x23] = mArchValue % 10000;
    mGlobals[0x24] = mArchValue / 10000;
    mGlobals[0x21] = mObjectsValue % 10000;
    mGlobals[0x22] = mObjectsValue / 10000;
    if (version < 101) {
        int unused[8];
        int unusedCount = 1;
        buffer->Recon32(&unusedCount, 1);
        ReconInt(buffer, unused, 8);
        for (int i = 0; i < 5; i++) {
            buffer->Recon32(&unusedCount, 1);
            ReconInt(buffer, unused, 8);
        }
    }
    if (buffer->IsReading()) {
        if (version < 0x40 || !IsValidSpeed(mGlobals[0x12])) {
            mGlobals[0x12] = 0;
            mGlobals[0x10] = 0;
        }
        SetSpeed((SimSpeed)mGlobals[0x12]);
        mGlobals[0x1d] = GameTime::DaysInAMonth;
        mGlobals[0x1e] = cXObject::GetFreeWill();
    }
    field_0xd0 = 0;
    UpdateSpeed();
}
