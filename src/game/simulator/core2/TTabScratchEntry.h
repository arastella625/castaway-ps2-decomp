#ifndef GAME_SIMULATOR_CORE2_TTABSCRATCHENTRY_H
#define GAME_SIMULATOR_CORE2_TTABSCRATCHENTRY_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/ITreeTableEntry.h"


// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class TTabScratchEntry : public ITreeTableEntry {
public:
    s16 field_0x4; // 0x04
    s16 field_0x6; // 0x06
    // GetAd(i) is this + 8 + i * 16 and GetMinRef(i) adds 6 to it: sixteen 16-byte ads,
    // TreeTableAdScratch's size and field offsets.
    TreeTableAdScratch mAds[16]; // 0x08
    u32 field_0x108; // 0x108  attenuation; SetCustomAttenuation stores 0 here
    f32 field_0x10c; // 0x10c
    u16 field_0x110; // 0x110  flags; bit 6 is set when *not* available to adults
    s16 field_0x112; // 0x112
    s16 field_0x114; // 0x114
    s16 field_0x116; // 0x116
    s32 field_0x118; // 0x118

    void CopyFrom(const ITreeTableEntry *other); // 0x1C3768  Wii's name
    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    int GetOrderIndex() const;
    void SetOrderIndex(int a);
    s16 GetIndex() const;
    int GetAvailableToVisitors() const;
    void SetAvailableToVisitors(bool a);
    int GetCanJoin() const;
    void SetCanJoin(bool a);
    int GetImmediate() const;
    void SetImmediate(bool a);
    int GetAllowConsecutive() const;
    void SetAllowConsecutive(bool a);
    int GetAvailableToGhosts() const;
    void SetAvailableToGhosts(bool a);
    int GetAvailableToAdults() const;
    void SetAvailableToAdults(bool a);
    int GetAvailableToVisitingPlayers() const;
    void SetAvailableToVisitingPlayers(bool a);
    int GetAvailableToCats() const;
    void SetAvailableToCats(bool a);
    int GetAvailableToLargeDogs() const;
    void SetAvailableToLargeDogs(bool a);
    int GetAvailableToSmallDogs() const;
    void SetAvailableToSmallDogs(bool a);
    int GetAvailableToChimps() const;
    void SetAvailableToChimps(bool a);
    int GetAvailableToBoars() const;
    void SetAvailableToBoars(bool a);
    int GetAvailableInDemo() const;
    void SetAvailableInDemo(bool a);
    int GetAllowOnSelf() const;
    void SetAllowOnSelf(bool a);
    s16 GetJoinIndex() const;
    void SetJoinIndex(int value);
    int GetDebugOnly() const;
    void SetDebugOnly(bool a);
    int GetAllowDynamicAds() const;
    void SetAllowDynamicAds(bool a);
    int GetAutoFirstSelect() const;
    void SetAutoFirstSelect(bool a);
    int GetManualOnly() const;
    int CountAds() const;
    const s16 &GetRangeRef(int i) const;
    const s16 &GetMinRef(int i) const;
    const s16 &GetPersonalityVarRef(int i) const;
    const ITreeTableAd &GetAd(int i) const;
    ITreeTableAd &GetAd(int i);
    void SetAd(int i, const ITreeTableAd &ad);
    s16 GetActionTreeID() const;
    void SetActionTreeID(s16 value);
    s16 GetCheckTreeID() const;
    void SetCheckTreeID(s16 value);
    u32 GetAttenuation() const;
    void SetAttenuation(Attenuation value);
    f32 GetAttenuationValue(bool visible) const;
    f32 GetCustomAttenuationValue() const;
    void SetCustomAttenuation(f32 value);
    s16 GetAutonomyThreshold() const;
    void SetAutonomyThreshold(s16 value);
    int GetIgnorePrefixTree() const;
    void SetIgnorePrefixTree(bool a);
    int GetMustRun() const;
    void SetMustRun(bool a);
    const char *GetName() const;
    void SetName(const BString2 &a);
    int GetUseCustomActivation() const;
    void SetUseCustomActivation(bool a);
    void GetActivationSubtile(u8 &a, u8 &b) const;
    void SetActivationSubtile(u8 a, u8 b);
    void GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const;
    void SetActivationExtents(u8 a, u8 b, u8 c, u8 d);
    int GetFlags() const;
    virtual ~TTabScratchEntry();
};

// The attenuation levels, as the game's data has them: 0.002, 0.02 and 0.1 for both sets.
extern f32 gLowAttenuation;         // 0x492434
extern f32 gModerateAttenuation;    // 0x492438
extern f32 gHighAttenuation;        // 0x49243C
extern f32 gVisLowAttenuation;      // 0x492440
extern f32 gVisModerateAttenuation; // 0x492444
extern f32 gVisHighAttenuation;     // 0x492448

// Wii: CalculateAttenuationValue(bool, int, float), inlined on PS2. Attenuation 0 is the custom
// value, 1 none, 2 to 4 low, moderate and high; anything else is 0.02.
inline f32 CalculateAttenuationValue(bool visible, int attenuation, f32 custom)
{
    if (visible) {
        switch (attenuation) {
        case 0:
            return custom;
        case 1:
            return 0.0f;
        case 2:
            return gVisLowAttenuation;
        case 3:
            return gVisModerateAttenuation;
        case 4:
            return gVisHighAttenuation;
        }
        return 0.02f;
    }
    switch (attenuation) {
    case 0:
        return custom;
    case 1:
        return 0.0f;
    case 2:
        return gLowAttenuation;
    case 3:
        return gModerateAttenuation;
    case 4:
        return gHighAttenuation;
    }
    return 0.02f;
}

#endif
