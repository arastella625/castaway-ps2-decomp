#include "AptMembersIndex.h"
#include "AptArray.h"
#include "common/eastl.h"

#define APTARRAY_CPP APT_SOURCE_DIR "AptArray.cpp"

// Releases the shared method objects at shutdown, in the Wii's order.
void AptArray::CleanNativeFunctions()
{
    if (psMethod_concat) {
        psMethod_concat->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x5f);
        psMethod_concat = 0;
    }
    if (psMethod_join) {
        psMethod_join->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x60);
        psMethod_join = 0;
    }
    if (psMethod_pop) {
        psMethod_pop->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x61);
        psMethod_pop = 0;
    }
    if (psMethod_push) {
        psMethod_push->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x62);
        psMethod_push = 0;
    }
    if (psMethod_shift) {
        psMethod_shift->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x63);
        psMethod_shift = 0;
    }
    if (psMethod_unshift) {
        psMethod_unshift->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x64);
        psMethod_unshift = 0;
    }
    if (psMethod_reverse) {
        psMethod_reverse->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x65);
        psMethod_reverse = 0;
    }
    if (psMethod_sort) {
        psMethod_sort->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x66);
        psMethod_sort = 0;
    }
    if (psMethod_splice) {
        psMethod_splice->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x67);
        psMethod_splice = 0;
    }
    if (psMethod_slice) {
        psMethod_slice->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x68);
        psMethod_slice = 0;
    }
    if (psMethod_sortOn) {
        psMethod_sortOn->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x69);
        psMethod_sortOn = 0;
    }
}

void AptArray::DestroyGCPointers()
{
    AptObject::DestroyGCPointers();
    for (int i = 0; i < mCount; i++) {
        if (mItems[i]) {
            mItems[i]->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x8a);
            mItems[i] = 0;
        }
    }
    if (mItems)
        gpNonGCPoolManager->Deallocate(mItems, mCapacity * 4);
    // The Wii's order; the scheduler turns it into the game's.
    mItems = 0;
    mCount = 0;
    mCapacity = 0;
}

void AptArray::RegisterReferences() const
{
    AptObject::RegisterReferences();
    for (int i = 0; i < mCount; i++) {
        if (mItems[i])
            sReferenceRegistrationCb(this, mItems[i], "Element");
    }
}

// Grows the buffer to the next power of two that holds count elements, at least 8.
// NON_MATCHING: 3 words (dr.ps1). Two are the prologue's `move $s1, $a0`, which the game
// schedules two `sq`s earlier. The third is the bit-count loop: the game's is seven words
// (one instruction, four nops, the branch and its delay slot), where asm_filter.py pads short
// loops to six, so this is evidence for the open loop-padding question rather than a source
// difference. Tried: one variable or two for the bit count and the capacity, the loop as
// for, while and with a copy of count, the stores in either order.
#ifdef NON_MATCHING
void AptArray::_reserve(int count)
{
    if (mCapacity < count) {
        // One variable for the bit count and the capacity: the game keeps both in s2.
        int capacity = 0;
        for (count--; count; count >>= 1)
            capacity++;
        capacity = 1 << capacity;
        if (capacity < 8)
            capacity = 8;
        AptValue **items = (AptValue **)gpNonGCPoolManager->Allocate(capacity * 4);
        memset(items, 0, capacity * 4);
        if (mItems) {
            memcpy(items, mItems, mCapacity * 4);
            gpNonGCPoolManager->Deallocate(mItems, mCapacity * 4);
        }
        mItems = items;
        mCapacity = capacity;
    }
}
#endif

void AptArray::set(int index, AptValue *value)
{
    if (index < 0)
        return;
    _reserve(index + 1);
    SetAt(index, value);
    // Through a local, as on Wii; assigning the field inside the if gives a branch, not movn.
    int count = mCount;
    if (index + 1 > count)
        count = index + 1;
    mCount = count;
}

AptValue *AptArray::get(int index)
{
    if (index < 0 || index >= mCount)
        return gpUndefinedValue;
    AptValue *value = GetAt(index);
    if (!value)
        value = gpUndefinedValue;
    return value;
}

// Array.join: each element's string, separated.
void AptArray::toString(EAStringC &out, const char *separator)
{
    // A named string in its own block: a temporary takes a second stack slot.
    {
        EAStringC empty("");
        out = empty;
    }
    for (int i = 0; i < mCount; i++) {
        AptValue *value = GetAt(i);
        if (value) {
            EAStringC text;
            value->toString(text);
            out += text;
        }
        if (i < mCount - 1)
            out += separator;
    }
}

int _isIndex(const char *name)
{
    if (atoi(name) == 0)
        return *name == '0';
    return 1;
}

// A numeric member name sets that element; undefined stands in for a null value.
int AptArray::objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value)
{
    if (_isIndex(name->c_str())) {
        int index = atoi(name->c_str());
        // A new local: reassigning the parameter swaps the two saved registers.
        AptValue *element = value;
        if (!element)
            element = gpUndefinedValue;
        context->c_array()->set(index, element);
        return 1;
    }
    return 0;
}

inline unsigned int ArrayMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *ArrayMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 8 && length >= 3) {
        int key = hash(text, length);
        if (key <= 27 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}
