#ifndef GAME_SIMULATOR_CORE2_ITREETABLEENTRY_H
#define GAME_SIMULATOR_CORE2_ITREETABLEENTRY_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/TreeTableAdScratch.h"

class BString2;

// Wii: ITreeTableEntry, one entry of an object's tree table (TTAB): the action and check
// trees, who it is offered to, its autonomy threshold, attenuation and sixteen ads. The
// slots are the Wii vtable of TTabScratchEntry, 74 functions and the destructor last; PS2
// proves 1 (QueryInterface calls AddRef). Slot 74, the destructor, is the class's: the interface
// declares none, since ~TTabScratchEntry stores only its own vtable (0x4B7820).
class ITreeTableEntry {
public:
    // Wii: ITreeTableEntry::Attenuation. 0 the custom value, 1 none, 2 to 4 low, moderate
    // and high (CalculateAttenuationValue).
    enum Attenuation { };

    virtual int QueryInterface(u32 id, void **out) = 0;
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual int GetOrderIndex() const = 0;
    virtual void SetOrderIndex(int a) = 0;
    virtual s16 GetIndex() const = 0;
    virtual int GetAvailableToVisitors() const = 0;
    virtual void SetAvailableToVisitors(bool a) = 0;
    virtual int GetCanJoin() const = 0;
    virtual void SetCanJoin(bool a) = 0;
    virtual int GetImmediate() const = 0;
    virtual void SetImmediate(bool a) = 0;
    virtual int GetAllowConsecutive() const = 0;
    virtual void SetAllowConsecutive(bool a) = 0;
    virtual int GetAvailableToGhosts() const = 0;
    virtual void SetAvailableToGhosts(bool a) = 0;
    virtual int GetAvailableToAdults() const = 0;
    virtual void SetAvailableToAdults(bool a) = 0;
    virtual int GetAvailableToVisitingPlayers() const = 0;
    virtual void SetAvailableToVisitingPlayers(bool a) = 0;
    virtual int GetAvailableToCats() const = 0;
    virtual void SetAvailableToCats(bool a) = 0;
    virtual int GetAvailableToLargeDogs() const = 0;
    virtual void SetAvailableToLargeDogs(bool a) = 0;
    virtual int GetAvailableToSmallDogs() const = 0;
    virtual void SetAvailableToSmallDogs(bool a) = 0;
    virtual int GetAvailableToChimps() const = 0;
    virtual void SetAvailableToChimps(bool a) = 0;
    virtual int GetAvailableToBoars() const = 0;
    virtual void SetAvailableToBoars(bool a) = 0;
    virtual int GetAvailableInDemo() const = 0;
    virtual void SetAvailableInDemo(bool a) = 0;
    virtual int GetAllowOnSelf() const = 0;
    virtual void SetAllowOnSelf(bool a) = 0;
    virtual s16 GetJoinIndex() const = 0;
    virtual void SetJoinIndex(int value) = 0;
    virtual int GetDebugOnly() const = 0;
    virtual void SetDebugOnly(bool a) = 0;
    virtual int GetAllowDynamicAds() const = 0;
    virtual void SetAllowDynamicAds(bool a) = 0;
    virtual int GetAutoFirstSelect() const = 0;
    virtual void SetAutoFirstSelect(bool a) = 0;
    virtual int GetManualOnly() const = 0;
    virtual int CountAds() const = 0;
    virtual const s16 &GetRangeRef(int i) const = 0;
    virtual const s16 &GetMinRef(int i) const = 0;
    virtual const s16 &GetPersonalityVarRef(int i) const = 0;
    virtual const ITreeTableAd &GetAd(int i) const = 0;
    virtual ITreeTableAd &GetAd(int i) = 0;
    virtual void SetAd(int i, const ITreeTableAd &ad) = 0;
    virtual s16 GetActionTreeID() const = 0;
    virtual void SetActionTreeID(s16 value) = 0;
    virtual s16 GetCheckTreeID() const = 0;
    virtual void SetCheckTreeID(s16 value) = 0;
    virtual u32 GetAttenuation() const = 0;
    virtual void SetAttenuation(Attenuation value) = 0;
    virtual f32 GetAttenuationValue(bool visible) const = 0;
    virtual f32 GetCustomAttenuationValue() const = 0;
    virtual void SetCustomAttenuation(f32 value) = 0;
    virtual s16 GetAutonomyThreshold() const = 0;
    virtual void SetAutonomyThreshold(s16 value) = 0;
    virtual int GetIgnorePrefixTree() const = 0;
    virtual void SetIgnorePrefixTree(bool a) = 0;
    virtual int GetMustRun() const = 0;
    virtual void SetMustRun(bool a) = 0;
    virtual const char *GetName() const = 0;
    virtual void SetName(const BString2 &a) = 0;
    virtual int GetUseCustomActivation() const = 0;
    virtual void SetUseCustomActivation(bool a) = 0;
    virtual void GetActivationSubtile(u8 &a, u8 &b) const = 0;
    virtual void SetActivationSubtile(u8 a, u8 b) = 0;
    virtual void GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const = 0;
    virtual void SetActivationExtents(u8 a, u8 b, u8 c, u8 d) = 0;
    // An int: the quick-data entry returns the whole word, the scratch entry its short.
    virtual int GetFlags() const = 0;
};

#endif
