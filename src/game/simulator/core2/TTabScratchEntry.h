#ifndef GAME_SIMULATOR_CORE2_TTABSCRATCHENTRY_H
#define GAME_SIMULATOR_CORE2_TTABSCRATCHENTRY_H

#include "common/types.h"
#include "game/simulator/core2/TreeTableAdScratch.h"

class BString2;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class TTabScratchEntry {
public:
    u8 pad_0x0[0x4];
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

    s16 GetIndex() const;
    int GetAvailableToVisitors() const;
    int GetCanJoin() const;
    int GetImmediate() const;
    int GetAllowConsecutive() const;
    int GetAvailableToGhosts() const;
    int GetAvailableToCats() const;
    int GetAvailableToLargeDogs() const;
    int GetAvailableToSmallDogs() const;
    int GetAvailableToChimps() const;
    void SetAvailableToChimps(bool a);
    int GetAvailableToBoars() const;
    void SetAvailableToBoars(bool a);
    int GetAvailableInDemo() const;
    int GetAllowOnSelf() const;
    void SetAllowOnSelf(bool a);
    s16 GetJoinIndex() const;
    int GetDebugOnly() const;
    int GetAutoFirstSelect() const;
    int GetAvailableToVisitingPlayers() const;
    int GetIgnorePrefixTree() const;
    int GetMustRun() const;
    int GetAllowDynamicAds() const;
    void SetAllowDynamicAds(bool a);
    int CountAds() const;
    s16 GetActionTreeID() const;
    void SetActionTreeID(s16 value);
    s16 GetCheckTreeID() const;
    void SetCheckTreeID(s16 value);
    u32 GetAttenuation() const;
    f32 GetCustomAttenuationValue() const;
    s16 GetAutonomyThreshold() const;
    void SetAutonomyThreshold(s16 value);
    void SetName(const BString2 &a);
    int GetOrderIndex() const;
    void SetOrderIndex(int a);
    int GetUseCustomActivation() const;
    void SetUseCustomActivation(bool a);
    void GetActivationSubtile(u8 &a, u8 &b) const;
    void SetActivationSubtile(u8 a, u8 b);
    void GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const;
    void SetActivationExtents(u8 a, u8 b, u8 c, u8 d);
    void AddRef();

    void SetAvailableToVisitors(bool a);
    void SetCanJoin(bool a);
    void SetImmediate(bool a);
    void SetAllowConsecutive(bool a);
    void SetAvailableToGhosts(bool a);
    int GetAvailableToAdults() const;
    void SetAvailableToAdults(bool a);
    void SetAvailableToCats(bool a);
    void SetAvailableToLargeDogs(bool a);
    void SetAvailableToSmallDogs(bool a);
    void SetAvailableInDemo(bool a);
    void SetJoinIndex(int value);
    void SetDebugOnly(bool a);
    void SetAutoFirstSelect(bool a);
    void SetAvailableToVisitingPlayers(bool a);
    void SetIgnorePrefixTree(bool a);
    void SetMustRun(bool a);
    int GetManualOnly() const;
    const s16 &GetRangeRef(int i) const;
    const s16 &GetMinRef(int i) const;
    const s16 &GetPersonalityVarRef(int i) const;
    const TreeTableAdScratch &GetAd(int i) const;
    TreeTableAdScratch &GetAd(int i);
    void SetCustomAttenuation(f32 value);
    s16 GetFlags() const;
};

#endif
