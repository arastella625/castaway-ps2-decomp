#ifndef GAME_SIMULATOR_CORE_MOTIVES_H
#define GAME_SIMULATOR_CORE_MOTIVES_H

#include "common/types.h"
#include "game/simulator/core2/PiecewiseFn.h"

class ITreeTableAd;
class cXObject;
class cXPerson;

// Wii: what GetMotiveConstantsClient returns. Only the call Init makes is declared.
class MotiveConstantsClient {
public:
    virtual void Slot1();
    virtual void Slot2();
    virtual void UpdateConstants(); // +0x18; name ours
};

extern MotiveConstantsClient sMotiveConstantsClient; // 0x510800, name ours
inline MotiveConstantsClient *GetMotiveConstantsClient() { return &sMotiveConstantsClient; }
extern int sConstantsUpdated;                        // 0x4925A0

// Wii: Motives, a Sim's sixteen motives and how fast each decays. A Sim holds one at +0x13C;
// cXPerson.h has the fields under its own names.
class Motives {
public:
    f32 mDecay[16];      // 0x00  per tick of SimMotives; name ours
    cXPerson *mPerson;   // 0x40
    f32 mMotives[16];    // 0x44  -100 to 100
    f32 mOldMotives[16]; // 0x84  the values Cleanup last left; name ours

    Motives() { Init(); }             // Wii: __ct__7MotivesFv
    void InitDecayRates();            // 0x1FEF80
    void Init();                      // 0x24FFA8
    // Its body: Neighbor's constructor has it inline, after the call that Motives() makes.
    void InitInline()
    {
        if (!sConstantsUpdated)
            GetMotiveConstantsClient()->UpdateConstants();
        for (int i = 0; i < 16; i++)
            mMotives[i] = 0.0f;
        for (int i = 0; i < 16; i++)
            mOldMotives[i] = 0.0f;
        mPerson = 0;
    }
    void SetPerson(cXPerson *person); // 0x250040
    void Cleanup();                   // 0x250048
    void Sim();                       // 0x1FEA60  Wii's name
};

// Wii: MotiveCurve, what a motive's value is worth to the Sim.
class MotiveCurve : public PiecewiseFn {
public:
    int mMotive; // 0x10  Wii: GetMotive

    MotiveCurve() { mMotive = -1; }
    void SetMotive(int motive) { mMotive = motive; }
};

class MotiveCurveSet {
public:
    MotiveCurve *mCurves; // 0x00
    int mCount;           // 0x04

    MotiveCurveSet(MotiveCurve *curves, int count) : mCurves(curves), mCount(count) {}
    int size() const { return mCount; }
    MotiveCurve *begin() { return mCurves; }
    MotiveCurve *end() { return mCurves + mCount; }
    MotiveCurve &operator[](int index) { return mCurves[index]; }
    void LoadFromFile(u32 resFile, s16 id); // 0x1FF120
};

// Wii: MotiveCurveTable, a set that owns its curves, one a motive from 0, each with room for
// this many points. Both functions are inlined on PS2 (HUDTarget).
class MotiveCurveTable : public MotiveCurveSet {
public:
    MotiveCurveTable(int count, int maxPoints) : MotiveCurveSet(0, count)
    {
        mCurves = new MotiveCurve[count];
        for (int i = 0; i < count; i++) {
            mCurves[i].SetMaxPoints(maxPoints);
            mCurves[i].SetMotive(i);
        }
    }
    ~MotiveCurveTable()
    {
        delete[] mCurves;
        mCurves = 0;
    }
};

template <int count>
class MotiveCurveArray : public MotiveCurveSet {
public:
    MotiveCurve mArray[count]; // 0x08

    MotiveCurveArray() : MotiveCurveSet(mArray, count) {}
};

// Wii: MotiveEffects, how an advertised motive change scores for a Sim.
class MotiveEffects : public MotiveCurveArray<11> {
public:
    cXPerson *mPerson; // 0xe4
    Motives *mMotives; // 0xe8

    MotiveEffects(cXPerson *person); // 0x1FF228
    f32 GetCurrentScore(); // 0x1FF348  Wii's name
    f32 GetInteractionScore(const class ITreeTableEntry *entry, cXObject *object, int relationship); // 0x1FF480  Wii's name
    f32 CalcRelationshipModifier(cXObject *object, const ITreeTableAd *ad, int relationship); // 0x1FF7F8
};

#endif
