#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

s16 TreeTableEntryQuickData::GetIndex() const
{
    return field_0x4->field_0x14;
}

int TreeTableEntryQuickData::GetOrderIndex() const
{
    return field_0x4->field_0x1a;
}

s16 TreeTableEntryQuickData::GetJoinIndex() const
{
    return field_0x4->field_0x18;
}

int TreeTableEntryQuickData::CountAds() const
{
    return 0x10;
}

s16 TreeTableEntryQuickData::GetActionTreeID() const
{
    return field_0x4->field_0x2;
}

s16 TreeTableEntryQuickData::GetCheckTreeID() const
{
    return field_0x4->field_0x0;
}

u32 TreeTableEntryQuickData::GetAttenuation() const
{
    return (u16)field_0x4->field_0xc;
}

f32 TreeTableEntryQuickData::GetCustomAttenuationValue() const
{
    return field_0x4->field_0x8;
}

s16 TreeTableEntryQuickData::GetAutonomyThreshold() const
{
    return field_0x4->field_0x16;
}

int TreeTableEntryQuickData::GetFlags() const
{
    return field_0x4->field_0x10;
}

void TreeTableEntryQuickData::SetOrderIndex(int a)
{
}

void TreeTableEntryQuickData::SetAvailableToVisitors(bool a)
{
}

void TreeTableEntryQuickData::SetCanJoin(bool a)
{
}

void TreeTableEntryQuickData::SetImmediate(bool a)
{
}

void TreeTableEntryQuickData::SetAllowConsecutive(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToGhosts(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToAdults(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToCats(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToLargeDogs(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToSmallDogs(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToChimps(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToBoars(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableInDemo(bool a)
{
}

void TreeTableEntryQuickData::SetAllowOnSelf(bool a)
{
}

void TreeTableEntryQuickData::SetJoinIndex(int a)
{
}

void TreeTableEntryQuickData::SetDebugOnly(bool a)
{
}

void TreeTableEntryQuickData::SetAutoFirstSelect(bool a)
{
}

void TreeTableEntryQuickData::SetAvailableToVisitingPlayers(bool a)
{
}

void TreeTableEntryQuickData::SetIgnorePrefixTree(bool a)
{
}

void TreeTableEntryQuickData::SetMustRun(bool a)
{
}

void TreeTableEntryQuickData::SetAllowDynamicAds(bool a)
{
}

// Empty on Wii: quick-data ads cannot be edited, so there is no ad to hand out.
ITreeTableAd &TreeTableEntryQuickData::GetAd(int a)
{
    return *(ITreeTableAd *)0;
}

void TreeTableEntryQuickData::SetAd(int a, const ITreeTableAd &b)
{
}

void TreeTableEntryQuickData::SetActionTreeID(s16 a)
{
}

void TreeTableEntryQuickData::SetCheckTreeID(s16 a)
{
}

void TreeTableEntryQuickData::SetCustomAttenuation(f32 a)
{
}

void TreeTableEntryQuickData::SetAutonomyThreshold(s16 a)
{
}

void TreeTableEntryQuickData::SetName(const BString2 &a)
{
}

void TreeTableEntryQuickData::SetUseCustomActivation(bool a)
{
}

void TreeTableEntryQuickData::SetActivationSubtile(u8 a, u8 b)
{
}

void TreeTableEntryQuickData::SetActivationExtents(u8 a, u8 b, u8 c, u8 d)
{
}

int TreeTableEntryQuickData::AddRef()
{
    return ++field_0x18;
}

// The getters below are Wii TreeTableEntry methods, inlined on PS2.

int TreeTableEntryQuickData::GetAvailableToVisitors() const
{
    return field_0x4->field_0x10 & 1;
}

int TreeTableEntryQuickData::GetCanJoin() const
{
    return (field_0x4->field_0x10 >> 1) & 1;
}

int TreeTableEntryQuickData::GetImmediate() const
{
    return (field_0x4->field_0x10 >> 2) & 1;
}

int TreeTableEntryQuickData::GetAllowConsecutive() const
{
    return (field_0x4->field_0x10 >> 3) & 1;
}

int TreeTableEntryQuickData::GetAvailableToGhosts() const
{
    return (field_0x4->field_0x10 >> 4) & 1;
}

// Bit 6 set means not for adults.
int TreeTableEntryQuickData::GetAvailableToAdults() const
{
    return ((field_0x4->field_0x10 >> 6) ^ 1) & 1;
}

int TreeTableEntryQuickData::GetAvailableToCats() const
{
    return (field_0x4->field_0x10 >> 13) & 1;
}

int TreeTableEntryQuickData::GetAvailableToLargeDogs() const
{
    return (field_0x4->field_0x10 >> 5) & 1;
}

int TreeTableEntryQuickData::GetAvailableToSmallDogs() const
{
    return (field_0x4->field_0x10 >> 14) & 1;
}

int TreeTableEntryQuickData::GetAvailableToChimps() const
{
    return (field_0x4->field_0x10 >> 18) & 1;
}

int TreeTableEntryQuickData::GetAvailableToBoars() const
{
    return (field_0x4->field_0x10 >> 19) & 1;
}

int TreeTableEntryQuickData::GetAvailableInDemo() const
{
    return (field_0x4->field_0x10 >> 15) & 1;
}

int TreeTableEntryQuickData::GetAllowOnSelf() const
{
    return (field_0x4->field_0x10 >> 16) & 1;
}

int TreeTableEntryQuickData::GetDebugOnly() const
{
    return (field_0x4->field_0x10 & 0x80) || ((const u16 *)field_0x4->mName)[0] == '!';
}

int TreeTableEntryQuickData::GetAutoFirstSelect() const
{
    return (field_0x4->field_0x10 >> 8) & 1;
}

int TreeTableEntryQuickData::GetAvailableToVisitingPlayers() const
{
    return (field_0x4->field_0x10 >> 9) & 1;
}

// An autonomy threshold of 100 or more: the Sim never picks it alone.
int TreeTableEntryQuickData::GetManualOnly() const
{
    return field_0x4->field_0x16 >= 100;
}

int TreeTableEntryQuickData::GetIgnorePrefixTree() const
{
    return (field_0x4->field_0x10 >> 10) & 1;
}

int TreeTableEntryQuickData::GetMustRun() const
{
    return (field_0x4->field_0x10 >> 11) & 1;
}

int TreeTableEntryQuickData::GetAllowDynamicAds() const
{
    return (field_0x4->field_0x10 >> 17) & 1;
}

const s16 &TreeTableEntryQuickData::GetRangeRef(int index) const
{
    return field_0x4->mAds[index].field_0x4;
}

const s16 &TreeTableEntryQuickData::GetMinRef(int index) const
{
    return field_0x4->mAds[index].field_0x2;
}

const s16 &TreeTableEntryQuickData::GetPersonalityVarRef(int index) const
{
    return field_0x4->mAds[index].field_0x0;
}

f32 TreeTableEntryQuickData::GetAttenuationValue(bool a) const
{
    return field_0x4->GetAttenuationValue(a);
}

int TreeTableEntryQuickData::GetUseCustomActivation() const
{
    return (field_0x4->field_0x10 >> 12) & 1;
}

void TreeTableEntryQuickData::GetActivationSubtile(u8 &x, u8 &y) const
{
    field_0x4->GetActivationSubtile(x, y);
}

void TreeTableEntryQuickData::GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const
{
    field_0x4->GetActivationExtents(a, b, c, d);
}

// Wii: TreeTableEntry::GetName through ELocString's const u16 * operator.
const char *TreeTableEntryQuickData::GetName() const
{
    return (const char *)(const u16 *)field_0x4->mName;
}

void TreeTableEntryQuickData::SetAttenuation(ITreeTableEntry::Attenuation a)
{
}

int TreeTableEntryQuickData::QueryInterface(u32 id, void **out)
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

int TreeTableEntryQuickData::Release()
{
    if (--field_0x18 != 0)
        return field_0x18;
    delete this;
    return 0;
}

TreeTableEntryQuickData::~TreeTableEntryQuickData()
{
    field_0x4 = 0;
    mAdCache.clear();
}

// The ad objects are made on first use and kept; an ad of all zeros shares ZERO_AD_QD. A
// missing ad comes back as a null reference.
const ITreeTableAd &TreeTableEntryQuickData::GetAd(int i) const
{
    TreeTableEntryQuickData *self = (TreeTableEntryQuickData *)this; // a cache: the lookup is const
    if ((TreeTableAdQuickData *)mAdCache[i] != 0)
        return *(TreeTableAdQuickData *)mAdCache[i];
    const TreeTableAd *ad = field_0x4->GetAdByID(i);
    if (ad == 0)
        return *(ITreeTableAd *)0;
    if (ad->field_0x2 == 0 && ad->field_0x0 == 0 && ad->field_0x4 == 0) {
        self->mAdCache[i] = ZERO_AD_QD;
        return *ZERO_AD_QD;
    }
    TreeTableAdQuickData *quick = new TreeTableAdQuickData(ad);
    self->mAdCache[i] = quick;
    return *quick;
}

// One cache slot per ad; the first entry made also makes ZERO_AD_QD, and keeps a reference.
TreeTableEntryQuickData::TreeTableEntryQuickData(const TreeTableEntry *entry)
    : field_0x4((TreeTableEntry *)entry), mAdCache(eastl::allocator()), field_0x18(0)
{
    if (entry)
        mAdCache.resize(entry->CountAds());
    if (ZERO_AD_QD == 0) {
        ZERO_AD_QD = new TreeTableAdQuickData(&ZERO_AD);
        ZERO_AD_QD->AddRef();
    }
}
