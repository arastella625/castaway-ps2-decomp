#include "game/simulator/core2/TTabScratchEntry.h"
#include "game/simulator/utility/BString2.h"

s16 TTabScratchEntry::GetIndex() const
{
    return field_0x112;
}

int TTabScratchEntry::GetAvailableToVisitors() const
{
    return field_0x110 & 1;
}

int TTabScratchEntry::GetCanJoin() const
{
    return (field_0x110 >> 1) & 1;
}

int TTabScratchEntry::GetImmediate() const
{
    return (field_0x110 >> 2) & 1;
}

int TTabScratchEntry::GetAllowConsecutive() const
{
    return (field_0x110 >> 3) & 1;
}

int TTabScratchEntry::GetAvailableToGhosts() const
{
    return (field_0x110 >> 4) & 1;
}

int TTabScratchEntry::GetAvailableToCats() const
{
    return (field_0x110 >> 13) & 1;
}

int TTabScratchEntry::GetAvailableToLargeDogs() const
{
    return (field_0x110 >> 5) & 1;
}

int TTabScratchEntry::GetAvailableToSmallDogs() const
{
    return (field_0x110 >> 14) & 1;
}

int TTabScratchEntry::GetAvailableToChimps() const
{
    return field_0x110 >> 15;
}

void TTabScratchEntry::SetAvailableToChimps(bool a)
{
}

int TTabScratchEntry::GetAvailableToBoars() const
{
    return field_0x110 >> 15;
}

void TTabScratchEntry::SetAvailableToBoars(bool a)
{
}

int TTabScratchEntry::GetAvailableInDemo() const
{
    return field_0x110 >> 15;
}

int TTabScratchEntry::GetAllowOnSelf() const
{
    return field_0x110 >> 15;
}

void TTabScratchEntry::SetAllowOnSelf(bool a)
{
}

s16 TTabScratchEntry::GetJoinIndex() const
{
    return field_0x116;
}

int TTabScratchEntry::GetDebugOnly() const
{
    return (field_0x110 >> 7) & 1;
}

int TTabScratchEntry::GetAutoFirstSelect() const
{
    return (field_0x110 >> 8) & 1;
}

int TTabScratchEntry::GetAvailableToVisitingPlayers() const
{
    return (field_0x110 >> 9) & 1;
}

int TTabScratchEntry::GetIgnorePrefixTree() const
{
    return (field_0x110 >> 10) & 1;
}

int TTabScratchEntry::GetMustRun() const
{
    return (field_0x110 >> 11) & 1;
}

int TTabScratchEntry::GetAllowDynamicAds() const
{
    return field_0x110 >> 15;
}

void TTabScratchEntry::SetAllowDynamicAds(bool a)
{
}

int TTabScratchEntry::CountAds() const
{
    return 0x10;
}

s16 TTabScratchEntry::GetActionTreeID() const
{
    return field_0x6;
}

void TTabScratchEntry::SetActionTreeID(s16 value)
{
    field_0x6 = value;
}

s16 TTabScratchEntry::GetCheckTreeID() const
{
    return field_0x4;
}

void TTabScratchEntry::SetCheckTreeID(s16 value)
{
    field_0x4 = value;
}

u32 TTabScratchEntry::GetAttenuation() const
{
    return field_0x108;
}

f32 TTabScratchEntry::GetCustomAttenuationValue() const
{
    return field_0x10c;
}

s16 TTabScratchEntry::GetAutonomyThreshold() const
{
    return field_0x114;
}

void TTabScratchEntry::SetAutonomyThreshold(s16 value)
{
    field_0x114 = value;
}

void TTabScratchEntry::SetName(const BString2 &a)
{
}

int TTabScratchEntry::GetOrderIndex() const
{
    return 0;
}

void TTabScratchEntry::SetOrderIndex(int a)
{
}

int TTabScratchEntry::GetUseCustomActivation() const
{
    return 0;
}

void TTabScratchEntry::SetUseCustomActivation(bool a)
{
}

void TTabScratchEntry::GetActivationSubtile(u8 &a, u8 &b) const
{
}

void TTabScratchEntry::SetActivationSubtile(u8 a, u8 b)
{
}

void TTabScratchEntry::GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const
{
}

void TTabScratchEntry::SetActivationExtents(u8 a, u8 b, u8 c, u8 d)
{
}

int TTabScratchEntry::AddRef()
{
    return ++field_0x118;
}

void TTabScratchEntry::SetAvailableToVisitors(bool a)
{
    field_0x110 &= ~0x1;
    if (a) {
        field_0x110 |= 0x1;
    }
}

void TTabScratchEntry::SetCanJoin(bool a)
{
    field_0x110 &= ~0x2;
    if (a) {
        field_0x110 |= 0x2;
    }
}

void TTabScratchEntry::SetImmediate(bool a)
{
    field_0x110 &= ~0x4;
    if (a) {
        field_0x110 |= 0x4;
    }
}

void TTabScratchEntry::SetAllowConsecutive(bool a)
{
    field_0x110 &= ~0x8;
    if (a) {
        field_0x110 |= 0x8;
    }
}

void TTabScratchEntry::SetAvailableToGhosts(bool a)
{
    field_0x110 &= ~0x10;
    if (a) {
        field_0x110 |= 0x10;
    }
}

int TTabScratchEntry::GetAvailableToAdults() const
{
    return !((field_0x110 >> 6) & 1);
}

void TTabScratchEntry::SetAvailableToAdults(bool a)
{
    field_0x110 &= ~0x40;
    if (!a) {
        field_0x110 |= 0x40;
    }
}

void TTabScratchEntry::SetAvailableToCats(bool a)
{
    field_0x110 &= ~0x2000;
    if (a) {
        field_0x110 |= 0x2000;
    }
}

void TTabScratchEntry::SetAvailableToLargeDogs(bool a)
{
    field_0x110 &= ~0x20;
    if (a) {
        field_0x110 |= 0x20;
    }
}

void TTabScratchEntry::SetAvailableToSmallDogs(bool a)
{
    field_0x110 &= ~0x4000;
    if (a) {
        field_0x110 |= 0x4000;
    }
}

void TTabScratchEntry::SetAvailableInDemo(bool a)
{
    field_0x110 &= ~0x8000;
    if (a) {
        field_0x110 |= 0x8000;
    }
}

void TTabScratchEntry::SetJoinIndex(int value)
{
    field_0x116 = value;
}

void TTabScratchEntry::SetDebugOnly(bool a)
{
    field_0x110 &= ~0x80;
    if (a) {
        field_0x110 |= 0x80;
    }
}

void TTabScratchEntry::SetAutoFirstSelect(bool a)
{
    field_0x110 &= ~0x100;
    if (a) {
        field_0x110 |= 0x100;
    }
}

void TTabScratchEntry::SetAvailableToVisitingPlayers(bool a)
{
    field_0x110 &= ~0x200;
    if (a) {
        field_0x110 |= 0x200;
    }
}

void TTabScratchEntry::SetIgnorePrefixTree(bool a)
{
    field_0x110 &= ~0x400;
    if (a) {
        field_0x110 |= 0x400;
    }
}

void TTabScratchEntry::SetMustRun(bool a)
{
    field_0x110 &= ~0x800;
    if (a) {
        field_0x110 |= 0x800;
    }
}

// A tree at or above autonomy 100 never runs autonomously.
int TTabScratchEntry::GetManualOnly() const
{
    return field_0x114 >= 100;
}

const s16 &TTabScratchEntry::GetRangeRef(int i) const
{
    return mAds[i].field_0x8;
}

const s16 &TTabScratchEntry::GetMinRef(int i) const
{
    return mAds[i].field_0x6;
}

const s16 &TTabScratchEntry::GetPersonalityVarRef(int i) const
{
    return mAds[i].field_0x4;
}

const ITreeTableAd &TTabScratchEntry::GetAd(int i) const
{
    return mAds[i];
}

ITreeTableAd &TTabScratchEntry::GetAd(int i)
{
    return mAds[i];
}

void TTabScratchEntry::SetCustomAttenuation(f32 value)
{
    field_0x10c = value;
    field_0x108 = 0;
}

int TTabScratchEntry::GetFlags() const
{
    return (s16)field_0x110;
}

f32 TTabScratchEntry::GetAttenuationValue(bool visible) const
{
    return CalculateAttenuationValue(visible, field_0x108, field_0x10c);
}

// Through the ad's virtual operator=.
void TTabScratchEntry::SetAd(int i, const ITreeTableAd &ad)
{
    (ITreeTableAd &)mAds[i] = ad;
}

void TTabScratchEntry::SetAttenuation(Attenuation value)
{
    field_0x108 = value;
}

int TTabScratchEntry::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x6bf3222b:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int TTabScratchEntry::Release()
{
    if (--field_0x118 != 0)
        return field_0x118;
    delete this;
    return 0;
}

// Empty: the compiler destroys the sixteen ads, last first, through their virtual destructor.
TTabScratchEntry::~TTabScratchEntry()
{
}

// The scratch entry has no name of its own.
const char *TTabScratchEntry::GetName() const
{
    static BString2 empty;
    return (const char *)empty.c_str();
}
