#ifndef GAME_SIMULATOR_OBJECTDATA_TREETABLEENTRYQUICKDATA_H
#define GAME_SIMULATOR_OBJECTDATA_TREETABLEENTRYQUICKDATA_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/simulator/core/Behavior.h"
#include "common/EGlobal.h"
#include "game/simulator/objectdata/TreeTableAdQuickData.h"
#include "game/simulator/core2/ITreeTableEntry.h"

class BString2;
class ITreeTableAd;

// Wii: TreeTableEntry, one interaction of an object's tree table. Each quick-data getter on
// Wii is a branch to the TreeTableEntry method of the same name; PS2 inlines them.
struct TreeTableEntry {
    s16 field_0x0; // 0x00  Wii: GetCheckTreeID
    s16 field_0x2; // 0x02  Wii: GetActionTreeID
    TreeTableAd *mAds; // 0x04  Wii: a VECTOR<TreeTableAd>; only its first word is read here
    f32 field_0x8; // 0x08  Wii: GetCustomAttenuationValue
    u16 field_0xc; // 0x0c  Wii: GetAttenuation
    u8 pad_0xe[0x2];
    // Wii: GetFlags. Signed: every bit getter shifts it with sra. Bits: 0 visitors, 1 can
    // join, 2 immediate, 3 allow consecutive, 4 ghosts, 5 large dogs, 6 not adults, 7 debug
    // only, 8 auto first select, 9 visiting players, 10 ignore prefix tree, 11 must run,
    // 12 custom activation, 13 cats, 14 small dogs, 15 in demo, 16 allow on self, 17 dynamic
    // ads, 18 chimps, 19 boars (from the Wii getter names).
    s32 field_0x10; // 0x10
    s16 field_0x14; // 0x14  Wii: GetIndex
    s16 field_0x16; // 0x16  Wii: GetAutonomyThreshold
    s16 field_0x18; // 0x18  Wii: GetJoinIndex
    s16 field_0x1a; // 0x1a  Wii: GetOrderIndex
    ELocString mName; // 0x1c  a name starting with '!' marks a debug-only entry
    // 0x20: activation, the subtile in bits 0-3 and 4-7, four 6-bit extents from bit 8. Read
    // both ways in the game: GetActivationSubtile's lw and mask for bits 0-3 and lbu, dsrl
    // for bits 4-7 come only from a u32 bitfield (masks on the word load a byte for both),
    // and GetActivationExtents matches only as shifts and masks on the word (2 words off as
    // bitfields).
    struct ActivationBits {
        u32 mSubtileX : 4;
        u32 mSubtileY : 4;
        u32 mExtents : 24;
    };
    union {
        u32 field_0x20;
        ActivationBits mActivation;
    };

    // Wii: TreeTableEntry::GetAttenuationValue, kept as a function on PS2.
    f32 GetAttenuationValue(bool a) const; // 0x1E3C40
    // Wii: TreeTableEntry::CountAds, a call there; inlined on PS2.
    int CountAds() const { return 16; }
    // Wii: TreeTableEntry::GetAdByID, the ad for one personality index, or null.
    const TreeTableAd *GetAdByID(int i) const; // 0x25B858

    // Inlined on PS2, so the entry stays in a register and each store makes the word reload.
    void GetActivationSubtile(u8 &x, u8 &y) const
    {
        x = mActivation.mSubtileX;
        y = mActivation.mSubtileY;
    }
    void GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const
    {
        a = (field_0x20 & 0x3f00) >> 8;
        b = (field_0x20 >> 14) & 0x3f;
        c = (field_0x20 >> 20) & 0x3f;
        d = field_0x20 >> 26;
    }
};

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Its vtable is ITreeTableEntry's 74 slots and the destructor (Release deletes through slot
// 74); the interface ID is 0x6BF3222B.
class TreeTableEntryQuickData : public ITreeTableEntry {
public:
    TreeTableEntry *field_0x4; // 0x04  cleared by the destructor
    // The ad objects handed out so far (Wii: vector<ConsoleAutoRefCount<TreeTableAdQuickData>>).
    eastl::vector<ConsoleAutoRefCount<TreeTableAdQuickData>, eastl::allocator> mAdCache; // 0x08
    s32 field_0x18; // 0x18

    s16 GetIndex() const;
    const char *GetName() const;
    int GetOrderIndex() const;
    int GetAvailableToVisitors() const;
    int GetCanJoin() const;
    int GetImmediate() const;
    int GetAllowConsecutive() const;
    int GetAvailableToGhosts() const;
    int GetAvailableToAdults() const;
    int GetAvailableToCats() const;
    int GetAvailableToLargeDogs() const;
    int GetAvailableToSmallDogs() const;
    int GetAvailableToChimps() const;
    int GetAvailableToBoars() const;
    int GetAvailableInDemo() const;
    int GetAllowOnSelf() const;
    s16 GetJoinIndex() const;
    int GetDebugOnly() const;
    int GetAutoFirstSelect() const;
    int GetAvailableToVisitingPlayers() const;
    int GetManualOnly() const;
    int CountAds() const;
    int GetIgnorePrefixTree() const;
    int GetMustRun() const;
    int GetAllowDynamicAds() const;
    // const on Wii (CFi), as the interface has them.
    const s16 &GetRangeRef(int index) const;
    const s16 &GetMinRef(int index) const;
    const s16 &GetPersonalityVarRef(int index) const;
    const ITreeTableAd &GetAd(int i) const;
    // Wii: ZERO_AD_QD, one shared ad for every ad whose three values are 0.
    static TreeTableAdQuickData *ZERO_AD_QD;
    // Wii: ZERO_AD, the all-zero ad ZERO_AD_QD wraps.
    static TreeTableAd ZERO_AD;
    s16 GetActionTreeID() const;
    s16 GetCheckTreeID() const;
    u32 GetAttenuation() const;
    f32 GetAttenuationValue(bool a) const;
    f32 GetCustomAttenuationValue() const;
    s16 GetAutonomyThreshold() const;
    int GetFlags() const;
    int GetUseCustomActivation() const;
    void GetActivationSubtile(u8 &x, u8 &y) const;
    void GetActivationExtents(u8 &a, u8 &b, u8 &c, u8 &d) const;
    void SetOrderIndex(int a);
    void SetAvailableToVisitors(bool a);
    void SetCanJoin(bool a);
    void SetImmediate(bool a);
    void SetAllowConsecutive(bool a);
    void SetAvailableToGhosts(bool a);
    void SetAvailableToAdults(bool a);
    void SetAvailableToCats(bool a);
    void SetAvailableToLargeDogs(bool a);
    void SetAvailableToSmallDogs(bool a);
    void SetAvailableToChimps(bool a);
    void SetAvailableToBoars(bool a);
    void SetAvailableInDemo(bool a);
    void SetAllowOnSelf(bool a);
    void SetJoinIndex(int a);
    void SetDebugOnly(bool a);
    void SetAutoFirstSelect(bool a);
    void SetAvailableToVisitingPlayers(bool a);
    void SetIgnorePrefixTree(bool a);
    void SetMustRun(bool a);
    void SetAllowDynamicAds(bool a);
    ITreeTableAd &GetAd(int a);
    void SetAd(int a, const ITreeTableAd &b);
    void SetActionTreeID(s16 a);
    void SetCheckTreeID(s16 a);
    void SetCustomAttenuation(f32 a);
    // Wii: empty; quick-data entries are read-only.
    void SetAttenuation(ITreeTableEntry::Attenuation a);
    void SetAutonomyThreshold(s16 a);
    void SetName(const BString2 &a);
    void SetUseCustomActivation(bool a);
    void SetActivationSubtile(u8 a, u8 b);
    void SetActivationExtents(u8 a, u8 b, u8 c, u8 d);
    TreeTableEntryQuickData(const TreeTableEntry *entry); // 0x259EE8
    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    virtual ~TreeTableEntryQuickData();
};

#endif
