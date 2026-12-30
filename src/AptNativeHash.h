#ifndef APTNATIVEHASH_H
#define APTNATIVEHASH_H

#include "common/types.h"
#include "EAStringC.h"

class AptValue;

// Where the strings in AddRef and Release calls of this header's inlines come from.
#define APTNATIVEHASH_H_FILE \
    "D:/Sandboxes/cronus/Urbz2/ui_ehagen/src/target/external/apt/source/Apt/AptNativeHash.h"

// Wii: AptHashItem, one slot of the table: 8 bytes. A key with no buffer (mData 0) is a slot
// never used, which ends a search; the shared empty string is a slot whose entry was removed.
struct AptHashItem {
    EAStringC mKey;   // 0x0
    AptValue *mValue; // 0x4
};

// Wii: AptNativeHash (AptNativeHash.cpp), an object's named members. 20 bytes: the Wii
// constructor stores five words. Lookup answers "__proto__" from +0x8 and "prototype" from
// +0xC before searching the table.
class AptNativeHash {
public:
    int mTableSize;       // 0x0: a power of two
    AptHashItem *mTable;  // 0x4: 0 until the first Set
    AptValue *mProto;     // 0x8: Wii Get__Proto__
    AptValue *mPrototype; // 0xC: Wii GetPrototype
    int mEventHandlers;   // 0x10: a mask of the clip events with handlers

    // The table and the hash itself come from the non-GC pool (Wii __dl).
    void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }

    AptNativeHash(int size);                                // 0x3A2418
    ~AptNativeHash();                                       // 0x3A2478
    void DestroyGCPointers();                               // 0x3A2580
    void Set(const EAStringC *name, AptValue *value);       // 0x3A26B0
    void Unset(const EAStringC *name);                      // 0x3A28B0
    AptValue *Lookup(const EAStringC *name) const;          // 0x3A2AB8
    AptHashItem *GetFirstItem();                            // 0x3A2BD0
    AptHashItem *GetNextItem(AptHashItem *item);            // 0x3A2C38
    void Expand();                                          // 0x3A2CA0: doubles the table
    void HashSet(const EAStringC *name, AptValue *value);   // 0x3A2D98
    AptHashItem *HashFindKey(const EAStringC *name) const;  // 0x3A32A8
    // Sets or clears the event bit of a clip event's name ("onEnterFrame" and the rest) when
    // a member of that name is set on anything but a character instance.
    void UpdateObjectMethods(AptValue *object, const EAStringC *name, int remove); // 0x3A34E8
    void RegisterReferences(const AptValue *owner) const;   // 0x3A35A8

    AptValue *Get__Proto__() const { return mProto; }
    AptValue *GetPrototype() const { return mPrototype; }
    // Out of line on Wii (in AptScriptFunction.cpp); 0x3B0458, which the names list calls
    // GetHashSize, is a different function.
    int GetHashSize() { return mTableSize; }
    void SetEventHandler(int events) { mEventHandlers |= events; }
    void RemoveEventHandler(int events) { mEventHandlers &= ~events; }
    int HasEventHandler(int events) const { return mEventHandlers & events; }
    int IsEmpty() const { return mTable == 0; }

    // The bodies below call AptValue's virtuals, so they follow AptValue in AptNativeHash.cpp;
    // the line numbers are the ones the game passes.
    inline void Set__Proto__(AptValue *value);   // lines 0x50, 0x51
    inline void Unset__Proto__();                // line 0x59
    inline void SetPrototype(AptValue *value);   // lines 0x66, 0x67
    inline void UnsetPrototype();                // line 0x6F
    inline void SetAt(int index, AptValue *value);       // lines 0xAA, 0xAB
    inline void OverwriteAt(int index, AptValue *value); // line 0xBE: the slot held no value
    static inline void UnsetAt(AptHashItem *item); // line 0xCF; static, by its __PRETTY_FUNCTION__
#ifndef APT_DEFINES_INLINE_COPIES
    inline
#endif
    void FirstAllocation(); // 0x3A3688, out of line in AptInlineCopies.cpp
};

#endif
