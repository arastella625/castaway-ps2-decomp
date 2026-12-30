#pragma implementation "game/EMemoryMeterWin.h"
#include "game/EMemoryMeterWin.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/interactor/Interactor.h"

// Objects up to this count cost 0xF5A bytes each; each one past it costs 0x2E0E more.
static const int kCheapObjects = 90;

// Puts the three shares in order, largest first.
static inline void SortShares(f32 &first, f32 &second, f32 &third)
{
    if (second < third) {
        f32 old = third;
        third = second;
        second = old;
    }
    if (first < second) {
        f32 old = first;
        first = second;
        second = old;
    }
    if (second < third) {
        f32 old = third;
        third = second;
        second = old;
    }
}

void EMemoryMeterWin::PollMemoryLevels()
{
    if (!mSkipPoll && _globals.mHouse && _globals.mHouse->mObjects) {
        f32 unused;
        f32 animKB;
        f32 otherKB;
        f32 count;
        f32 bytes;
        _globals.mHouse->mObjects->CountObjects(unused, animKB, otherKB, count, bytes);
        if (_globals.mHouse && _globals.mHouse->field_0x20)
            bytes += (f32)(u32)_globals.mHouse->field_0x20->field_0x10_a;
        int objects = (int)count;
        int cost = objects * 0xF5A;
        if (count > 90.0f)
            cost += (objects - kCheapObjects) * 0x2E0E;
        bytes += (f32)cost;
        bytes = bytes / 1024.0f - 400.0f;
        if (bytes < 0.0f)
            bytes = 0.0f;
        mModelShare = bytes * (1.0f / 1100.0f);
        mModelKB = (int)(bytes + 0.5f);
        animKB -= 40.0f;
        if (animKB < 0.0f)
            animKB = 0.0f;
        mAnimShare = animKB * (1.0f / 300.0f);
        mAnimKB = (int)(animKB + 0.5f);
        otherKB -= 200.0f;
        if (otherKB < 0.0f)
            otherKB = 0.0f;
        mOtherShare = otherKB * (1.0f / 600.0f);
        mOtherKB = (int)(otherKB + 0.5f);
        mObjectCount = (int)count;
        f32 first = mModelShare;
        f32 second = mAnimShare;
        f32 third = mOtherShare;
        SortShares(first, second, third);
        mRawLevel = mLevel = first + second * 0.3f + third * 0.1f;
        if (mLevel < 0.0f)
            mLevel = 0.0f;
        if (mLevel > 1.0f)
            mLevel = 1.0f;
    }
}

EMemoryMeterWin::EMemoryMeterWin()
{
    mLevel = 0.0f;
    mModelShare = 0.0f;
    mModelKB = 0;
    mAnimShare = 0.0f;
    mAnimKB = 0;
    mOtherShare = 0.0f;
    mOtherKB = 0;
    mObjectCount = 0;
    mSkipPoll = 0;
    Init();
}

EMemoryMeterWin::~EMemoryMeterWin()
{
    Reset();
}

void EMemoryMeterWin::Init()
{
}

void EMemoryMeterWin::Reset()
{
}

// The levels as they would be with `objects` more objects.
bool EMemoryMeterWin::TestPlacementCostOK(int objects, int otherKB, int modelKB)
{
    if (!_globals.mHouse)
        return false;
    if (!_globals.mHouse->mObjects)
        return false;
    f32 newModelKB = (f32)mModelKB + (f32)modelKB;
    f32 newAnimKB = (f32)mAnimKB + (f32)objects;
    f32 newOtherKB = (f32)mOtherKB + (f32)otherKB;
    int cost = 0;
    int count = mObjectCount + objects;
    if (count > kCheapObjects) {
        int extra = count - kCheapObjects;
        if (extra > objects)
            extra = objects;
        cost = extra * 0x2E0E;
    }
    newModelKB += (f32)(cost / 1024);
    f32 modelShare = newModelKB * (1.0f / 1100.0f);
    f32 animShare = newAnimKB * (1.0f / 300.0f);
    f32 otherShare = newOtherKB * (1.0f / 600.0f);
    f32 first = modelShare;
    f32 second = animShare;
    f32 third = otherShare;
    SortShares(first, second, third);
    return first + second * 0.3f + third * 0.1f < 1.0f;
}

// Any new state just reads the levels again.
void EMemoryMeterWin::SetState(Panelstate state)
{
    PollMemoryLevels();
}

void EMemoryMeterWin::SetEvent(PanelEvent event, u32 value)
{
}
