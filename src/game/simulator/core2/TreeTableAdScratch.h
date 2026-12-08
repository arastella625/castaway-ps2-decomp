#ifndef GAME_SIMULATOR_CORE2_TREETABLEADSCRATCH_H
#define GAME_SIMULATOR_CORE2_TREETABLEADSCRATCH_H

#pragma interface

#include "common/types.h"

// Wii: ITreeTableAd, one advertisement of a tree-table entry: which personality variable it
// reads and a min and range. The slots are the Wii vtable of TreeTableAdScratch; PS2 proves
// 1 (QueryInterface calls AddRef), 3 (TTabScratchEntry::SetAd), 4 to 7, 10 and 11
// (operator=). Slot 12, the destructor, is the class's: the interface declares none, since
// ~TreeTableAdScratch stores only its own vtable (0x4B7A88).
class ITreeTableAd {
public:
    virtual int QueryInterface(u32 id, void **out) = 0;
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual ITreeTableAd &operator=(const ITreeTableAd &other) = 0;
    virtual s16 GetPersonalityAd() const = 0;
    virtual void SetPersonalityAd(int value) = 0;
    virtual s16 GetMin() const = 0;
    virtual void SetMin(int value) = 0;
    virtual int GetMax() const = 0;
    virtual void SetMax(int value) = 0;
    virtual s16 GetRange() const = 0;
    virtual void SetRange(int value) = 0;
};

// Wii: TreeTableAdScratch, an ad held by value, 16 bytes: TTabScratchEntry has sixteen.
class TreeTableAdScratch : public ITreeTableAd {
public:
    s16 field_0x4; // 0x04  the personality variable
    s16 field_0x6; // 0x06  the min
    s16 field_0x8; // 0x08  the range
    u8 pad_0xa[0x2];
    s32 field_0xc; // 0x0c  the reference count

    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    ITreeTableAd &operator=(const ITreeTableAd &other);
    s16 GetPersonalityAd() const;
    void SetPersonalityAd(int value);
    s16 GetMin() const;
    void SetMin(int value);
    // The maximum is not stored: it is min + range, and SetMax stores the range.
    int GetMax() const;
    void SetMax(int value);
    s16 GetRange() const;
    void SetRange(int value);
    virtual ~TreeTableAdScratch();
};

#endif
