// Wii: AptNativeHash.cpp, the member table every script object has (AptNativeHash.h). An
// open-addressed table of power-of-two size, indexed by the key's case-folded FNV hash
// (EAStringC::CalculateHashValue). A key is looked for in its home slot, then up to eight
// slots above it, then the slots below it down to a window of sixteen; Set doubles the table
// when none of those is free.
#include "AptNativeHash.h"
#include "AptValue.h"
#include "_Apt.h"
#include "StringPool.h"

#define APTNATIVEHASH_CPP APT_SOURCE_DIR "AptNativeHash.cpp"

extern "C" void *memset(void *to, int value, unsigned int size);

// The string codes of the two members kept outside the table.
enum {
    kStringProto = 0x0,     // "__proto__", hash 0x6BBD
    kStringPrototype = 0x78 // "prototype", hash 0x699
};

// Wii: SpriteMembersIndex, gperf's table of a movie clip's member names.
struct SpriteMember {
    const char *mName; // 0x0
    int mCode;         // 0x4: 200 and up are the clip events
};
class SpriteMembersIndex {
public:
    static const SpriteMember *in_word_set(const char *text, unsigned int length); // 0x3A46B0
};
// The event bit of each clip event, by code - 200; -1 for codes that aren't events.
extern const int aSpriteGperfToActionFlag[]; // 0x4EACE0

inline void AptNativeHash::Set__Proto__(AptValue *value)
{
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x50);
    if (mProto)
        mProto->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x51);
    mProto = value;
}

inline void AptNativeHash::Unset__Proto__()
{
    if (mProto) {
        mProto->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x59);
        mProto = 0;
    }
}

inline void AptNativeHash::SetPrototype(AptValue *value)
{
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x66);
    if (mPrototype)
        mPrototype->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x67);
    mPrototype = value;
}

inline void AptNativeHash::UnsetPrototype()
{
    if (mPrototype) {
        mPrototype->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x6F);
        mPrototype = 0;
    }
}

inline void AptNativeHash::SetAt(int index, AptValue *value)
{
    AptValue *old = mTable[index].mValue;
    value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0xAA);
    if (old)
        old->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0xAB);
    mTable[index].mValue = value;
}

inline void AptNativeHash::OverwriteAt(int index, AptValue *value)
{
    value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0xBE);
    mTable[index].mValue = value;
}

inline void AptNativeHash::UnsetAt(AptHashItem *item)
{
    item->mValue->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0xCF);
    item->mValue = 0;
}

// Rounds the size up to a power of two.
// 23 of 24 words: the game's short power-of-two loop has one more nop of padding before its
// branch than asm_filter gives this build (logic and registers are the same). Only the
// Wii while shape was tried: padding follows from asm_filter, which stays as it is.
#ifdef NON_MATCHING
AptNativeHash::AptNativeHash(int size)
{
    mTableSize = size;
    mTable = 0;
    mProto = 0;
    mPrototype = 0;
    mEventHandlers = 0;
    if (size & (size - 1)) {
        int power = 1;
        while (power < size)
            power <<= 1;
        mTableSize = power;
    }
}
#endif

// BUG: drops the values without releasing them; DestroyGCPointers is what releases them.
AptNativeHash::~AptNativeHash()
{
    if (mTable) {
        for (int i = 0; i < mTableSize; i++) {
            if (mTable[i].mKey.IsValid()) {
                if (mTable[i].mValue)
                    mTable[i].mValue = 0;
                mTable[i].mKey.Invalidate();
            }
        }
        gpNonGCPoolManager->Deallocate(mTable, mTableSize * 8);
        mTable = 0;
    }
}

void AptNativeHash::DestroyGCPointers()
{
    UnsetPrototype();
    Unset__Proto__();
    if (!IsEmpty()) {
        for (int i = 0; i < mTableSize; i++) {
            if (mTable[i].mValue) {
                mTable[i].mValue->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_CPP, 0x84);
                mTable[i].mValue = 0;
            }
        }
        mEventHandlers = 0;
    }
}

void AptNativeHash::Set(const EAStringC *name, AptValue *value)
{
    if (value == 0) {
        Unset(name);
        return;
    }
    if (name->IsEmpty())
        return;
    unsigned int hash = name->UpdateHashValue();
    if (hash == 0x699 && name->EqualNoCase(*StringPool::GetString(kStringPrototype))) {
        SetPrototype(value);
        return;
    }
    if (hash == 0x6BBD && name->EqualNoCase(*StringPool::GetString(kStringProto))) {
        Set__Proto__(value);
        return;
    }
    if (IsEmpty())
        FirstAllocation();
    HashSet(name, value);
}

void AptNativeHash::Unset(const EAStringC *name)
{
    if (name->IsEmpty())
        return;
    unsigned int hash = name->UpdateHashValue();
    if (!IsEmpty()) {
        AptHashItem *item = HashFindKey(name);
        if (item) {
            item->mKey.Clear();
            UnsetAt(item);
            return;
        }
    }
    if (hash == 0x699 && name->EqualNoCase(*StringPool::GetString(kStringPrototype))) {
        UnsetPrototype();
        return;
    }
    if (hash == 0x6BBD && name->EqualNoCase(*StringPool::GetString(kStringProto)))
        Unset__Proto__();
}

AptValue *AptNativeHash::Lookup(const EAStringC *name) const
{
    unsigned int hash = name->UpdateHashValue();
    if (!IsEmpty()) {
        AptHashItem *item = HashFindKey(name);
        if (item)
            return item->mValue;
    }
    if (hash == 0x699 && name->EqualNoCase(*StringPool::GetString(kStringPrototype)))
        return mPrototype;
    if (hash == 0x6BBD && name->EqualNoCase(*StringPool::GetString(kStringProto)))
        return mProto;
    return 0;
}

AptHashItem *AptNativeHash::GetFirstItem()
{
    if (IsEmpty())
        return 0;
    for (int i = 0; i < mTableSize; i++) {
        if (mTable[i].mKey.IsValid() && !mTable[i].mKey.IsEmpty())
            return &mTable[i];
    }
    return 0;
}

AptHashItem *AptNativeHash::GetNextItem(AptHashItem *item)
{
    if (IsEmpty())
        return 0;
    AptHashItem *end = mTable + mTableSize;
    for (item++; item < end; item++) {
        if (item->mKey.IsValid() && !item->mKey.IsEmpty())
            return item;
    }
    return 0;
}

// Defined after Set, which calls it, and before Expand, which inlines it: the copy Set calls
// is emitted at the end of the file (0x3A3688).
inline void AptNativeHash::FirstAllocation()
{
    mTable = (AptHashItem *)gpNonGCPoolManager->Allocate(mTableSize * 8);
    memset(mTable, 0, mTableSize * 8);
}

// Moves every entry into a table twice the size, then lets the old one go.
void AptNativeHash::Expand()
{
    AptNativeHash larger(mTableSize * 2);
    larger.FirstAllocation();
    for (int i = 0; i < mTableSize; i++) {
        EAStringC *key = &mTable[i].mKey;
        if (key->IsValid() && !key->IsEmpty())
            larger.HashSet(key, mTable[i].mValue);
    }
    AptHashItem *table = mTable;
    mTable = larger.mTable;
    larger.mTable = table;
    int size = larger.mTableSize;
    larger.mTableSize = mTableSize;
    mTableSize = size;
    larger.DestroyGCPointers();
}

// Same search as HashFindKey; an unused slot (no buffer) ends it and takes the key, and the
// first emptied slot met is kept for when the key is not found.
// 283 of 324 words (aligned): the window clamp computes mTableSize - 1 before the compare in
// the game (as in HashFindKey), and the game keeps &s_EmptyInternalData in a saved register
// for the second loop only. Logic follows the Wii body.
#ifdef NON_MATCHING
void AptNativeHash::HashSet(const EAStringC *name, AptValue *value)
{
    int empty = -1;
    int index = name->GetHashValue() & (mTableSize - 1);
    if (!mTable[index].mKey.IsValid()) {
        mTable[index].mKey.Validate(*name);
        OverwriteAt(index, value);
        return;
    }
    if (mTable[index].mKey.IsEmpty())
        empty = index;
    else if (mTable[index].mKey.EqualNoCaseHash(*name)) {
        SetAt(index, value);
        return;
    }
    int low = index - 8;
    int high;
    if (low < 0) {
        low = 0;
        high = 16;
        if (mTableSize <= 16)
            high = mTableSize - 1;
    } else {
        high = index + 8;
        if (high > mTableSize - 1) {
            high = mTableSize - 1;
            low = high - 16;
            if (low < 0)
                low = 0;
        }
    }
    int i = index;
    int count = high - index;
    while (count--) {
        i++;
        if (!mTable[i].mKey.IsValid()) {
            mTable[i].mKey.Validate(*name);
            OverwriteAt(i, value);
            return;
        }
        if (mTable[i].mKey.IsEmpty()) {
            if (empty == -1)
                empty = i;
        } else if (mTable[i].mKey.EqualNoCaseHash(*name)) {
            SetAt(i, value);
            return;
        }
    }
    i = index;
    count = index - low;
    while (count--) {
        i--;
        if (!mTable[i].mKey.IsValid()) {
            mTable[i].mKey.Validate(*name);
            OverwriteAt(i, value);
            return;
        }
        if (mTable[i].mKey.IsEmpty()) {
            if (empty == -1)
                empty = i;
        } else if (mTable[i].mKey.EqualNoCaseHash(*name)) {
            SetAt(i, value);
            return;
        }
    }
    if (empty == -1) {
        Expand();
        HashSet(name, value);
        return;
    }
    mTable[empty].mKey = *name;
    OverwriteAt(empty, value);
}
#endif

// 141 of 144 words: the game computes mTableSize - 1 before 16 < mTableSize in the window
// clamp, and its movz takes them in the other order. Tried: if/assign, both ?: orders,
// nested if/else, the size in a local, high assigned first, mTableSize - 1 first.
#ifdef NON_MATCHING
AptHashItem *AptNativeHash::HashFindKey(const EAStringC *name) const
{
    int index = name->GetHashValue() & (mTableSize - 1);
    if (!mTable[index].mKey.IsValid())
        return 0;
    if (!mTable[index].mKey.IsEmpty() && mTable[index].mKey.EqualNoCaseHash(*name))
        return &mTable[index];
    int low = index - 8;
    int high;
    if (low < 0) {
        low = 0;
        high = 16;
        if (mTableSize <= 16)
            high = mTableSize - 1;
    } else {
        high = index + 8;
        if (high > mTableSize - 1) {
            high = mTableSize - 1;
            low = high - 16;
            if (low < 0)
                low = 0;
        }
    }
    int i = index;
    int count = high - index;
    while (count--) {
        i++;
        if (!mTable[i].mKey.IsValid())
            return 0;
        if (!mTable[i].mKey.IsEmpty() && mTable[i].mKey.EqualNoCaseHash(*name))
            return &mTable[i];
    }
    i = index;
    count = index - low;
    while (count--) {
        i--;
        if (!mTable[i].mKey.IsValid())
            return 0;
        if (!mTable[i].mKey.IsEmpty() && mTable[i].mKey.EqualNoCaseHash(*name))
            return &mTable[i];
    }
    return 0;
}
#endif

// 45 of 47 words: the inlined isCIH(false) reads the defined bit as sra 4, andi 1 in the
// game, and as sll 27, slti in this build. Tried: isCIH as nested if, assign of ||, ?:,
// return of ||; isUndefined as !, == 0, & 1 == 0, ^ 1; the result in an int or bool local.
#ifdef NON_MATCHING
void AptNativeHash::UpdateObjectMethods(AptValue *object, const EAStringC *name, int remove)
{
    if (object->isCIH(false))
        return;
    const SpriteMember *member = SpriteMembersIndex::in_word_set(name->c_str(), name->Size());
    if (member == 0)
        return;
    int code = member->mCode;
    if (code < 200)
        return;
    int events = aSpriteGperfToActionFlag[code - 200];
    if (events == -1)
        return;
    if (remove)
        RemoveEventHandler(events);
    else
        SetEventHandler(events);
}
#endif

void AptNativeHash::RegisterReferences(const AptValue *owner) const
{
    if (mProto)
        AptValue::sReferenceRegistrationCb(owner, mProto, StringPool::GetString(kStringProto)->c_str());
    if (mPrototype)
        AptValue::sReferenceRegistrationCb(owner, mPrototype,
                                           StringPool::GetString(kStringPrototype)->c_str());
    if (!IsEmpty()) {
        for (int i = 0; i < mTableSize; i++) {
            if (mTable[i].mValue)
                AptValue::sReferenceRegistrationCb(owner, mTable[i].mValue, mTable[i].mKey.c_str());
        }
    }
}
