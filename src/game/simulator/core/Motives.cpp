#include "game/simulator/core/Motives.h"

#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/TreeTableAdScratch.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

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

// The decay of each motive by the Sim's type: an adult, a cat, a dog. Then what each
// thousandth of four personality values adds to it. Names ours; Wii keeps them in one block
// after zodiacPersonalityValues.
extern const f32 sMotiveDecay[3][16];             // 0x4B9690
extern const f32 sMotiveDecayPersonality2[3][16]; // 0x4B9750
extern const f32 sMotiveDecayPersonality4[3][16]; // 0x4B9810
extern const f32 sMotiveDecayPersonality5[3][16]; // 0x4B98D0
extern const f32 sMotiveDecayPersonality6[3][16]; // 0x4B9990

// The motive of each curve.
extern const int sMotiveCurveMap[11]; // 0x4BC908

// 0x1FEF80
void Motives::InitDecayRates()
{
    if (mPerson && mPerson->GetNeighbor()) {
        int type = 0;
        switch (mPerson->GetSimType()) {
        case 0:
        case 1:
            type = 0;
            break;
        case 5:
            type = 0;
            break;
        case 2:
            type = 1;
            break;
        case 3:
        case 4:
            type = 2;
            break;
        }
        Neighbor *neighbor = mPerson->GetNeighbor();
        for (int i = 0; i < 16; i++) {
            mDecay[i] = sMotiveDecay[type][i];
            mDecay[i] += sMotiveDecayPersonality2[type][i] * neighbor->GetNeighborPersonData(2) * 0.001f;
            mDecay[i] += sMotiveDecayPersonality4[type][i] * neighbor->GetNeighborPersonData(4) * 0.001f;
            mDecay[i] += sMotiveDecayPersonality5[type][i] * neighbor->GetNeighborPersonData(5) * 0.001f;
            mDecay[i] += sMotiveDecayPersonality6[type][i] * neighbor->GetNeighborPersonData(6) * 0.001f;
        }
    }
}

// Wii: LoadFromFile. String n of the set is curve n's points.
// 0x1FF120
void MotiveCurveSet::LoadFromFile(u32 resFile, s16 id)
{
    AUTOPTR<StringSet> strings;
    strings.CreateInstance();
    strings->LoadRes(resFile, id);
    strings->GetStringCount(-1);
    for (int i = 1; i <= size(); i++) {
        MotiveCurve &curve = mCurves[i - 1];
        curve.Reset();
        const char *text = strings->GetString(i, -1);
        if (text)
            curve.AddPointsFromText(text);
    }
}

// Every curve starts as a straight line from -100 to 100.
// 0x1FF228
MotiveEffects::MotiveEffects(cXPerson *person) : mPerson(person), mMotives(person->GetMotives())
{
    PiecewisePt low;
    PiecewisePt high;
    low.mY = low.mX = -100.0f;
    high.mY = high.mX = 100.0f;
    for (int i = 0; i < size(); i++) {
        (*this)[i].SetMotive(sMotiveCurveMap[i]);
        (*this)[i].SetMaxPoints(4);
        (*this)[i].AddPoint(low);
        (*this)[i].AddPoint(high);
    }
}

// Wii: CalcRelationshipModifier. An ad is worth its minimum, or its maximum when its personality
// word names a relationship the Sim has with the object (a pet's master, or one of its pack).
// 0x1FF7F8
f32 MotiveEffects::CalcRelationshipModifier(cXObject *object, const ITreeTableAd *ad, int relationship)
{
    f32 result = ad->GetMin();
    if (relationship == 0)
        return result;
    switch (ad->GetPersonalityAd()) {
    case 0x17:
        if ((relationship & Neighbor::kMasterBit) && mPerson->IsDog())
            result = ad->GetMax();
        break;
    case 0x18:
        if ((relationship & Neighbor::kMineBit) && mPerson->IsCat())
            result = ad->GetMax();
        break;
    case 0x19:
        if ((relationship & Neighbor::kPackBit) && mPerson->IsDog())
            result = ad->GetMax();
        break;
    }
    return result;
}

// 0x24FFA8
void Motives::Init()
{
    if (!sConstantsUpdated)
        GetMotiveConstantsClient()->UpdateConstants();
    for (int i = 0; i < 16; i++)
        mMotives[i] = 0.0f;
    for (int i = 0; i < 16; i++)
        mOldMotives[i] = 0.0f;
    mPerson = 0;
}

// 0x250040
void Motives::SetPerson(cXPerson *person)
{
    mPerson = person;
}

// Wii: Cleanup, the end of every motive step: each motive is held between -100 and 100.
// 0x250048
void Motives::Cleanup()
{
    for (int i = 0; i < 16; i++) {
        if (mMotives[i] > 100.0f)
            mMotives[i] = 100.0f;
        if (mMotives[i] < -100.0f)
            mMotives[i] = -100.0f;
        mOldMotives[i] = mMotives[i];
    }
}
