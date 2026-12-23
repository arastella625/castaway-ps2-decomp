// The string value's inline functions come before EAStringC's inline bodies and after AptValue's.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptArray.h"
#include "AptScriptFunctionBase.h"
#include "AptCIH.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptNativeFunction.h"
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
int AptArray::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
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

extern "C" long strtol(const char *text, char **end, int base);
extern "C" void *memmove(void *to, const void *from, unsigned int size);
extern "C" void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *));

extern AptValue *gpfnScriptSortFunctionFunction; // 0x49E3D8
extern AptValue *gpfnScriptSortFunctionContext;  // 0x49E3DC
extern EAStringC strFieldName;                   // 0x5299B8

AptArray::AptArray() : AptObject((AptVirtualFunctionTable_Indices)0x16, 8)
{
    mCapacity = 0;
    mItems = 0;
    mCount = 0;
}

AptValue *AptArray::sMethod_concat(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        AptArray *result = new AptArray;
        for (int i = 0; i < array->mCount; i++)
            result->set(result->mCount, array->GetAt(i));
        for (int i = 0; i < count; i++) {
            AptValue *value = gAptActionInterpreter.stackAt(i);
            if (value->isArray()) {
                AptArray *other = value->c_array();
                for (int j = 0; j < other->mCount; j++)
                    result->set(result->mCount, other->GetAt(j));
            } else {
                result->set(result->mCount, value);
            }
        }
        return result;
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_join(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        EAStringC text;
        EAStringC separator;
        if (count > 0) {
            gAptActionInterpreter.stackAt(0)->toString(separator);
            array->toString(text, separator.c_str());
        } else {
            array->toString(text, ",");
        }
        AptString *result = AptString::Create();
        result->mString = text;
        return result;
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_pop(AptValue *self, int count)
{
    AptValue *result = gpUndefinedValue;
    if (self->isArray()) {
        AptArray *array = self->c_array();
        if (array->mCount > 0) {
            result = array->get(array->mCount - 1);
            array->mItems[--array->mCount] = 0;
        }
    }
    return result;
}

AptValue *AptArray::sMethod_push(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        for (int i = 0; i < count; i++)
            array->set(array->mCount, gAptActionInterpreter.stackAt(i));
        return AptInteger::Create(array->mCount);
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_shift(AptValue *self, int count)
{
    AptValue *result = gpUndefinedValue;
    if (self->isArray()) {
        AptArray *array = self->c_array();
        if (array->mCount > 0) {
            result = array->get(0);
            if (--array->mCount != 0)
                memmove(array->mItems, array->mItems + 1, array->mCount * sizeof(AptValue *));
            array->mItems[array->mCount] = 0;
        }
    }
    return result;
}

AptValue *AptArray::sMethod_unshift(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        array->_reserve(array->mCount + count);
        if (count) {
            memmove(array->mItems + count, array->mItems, array->mCount * sizeof(AptValue *));
            array->mCount += count;
            for (int i = 0; i < count; i++) {
                array->mItems[i] = 0;
                array->set(i, gAptActionInterpreter.stackAt(i));
            }
        }
        return AptInteger::Create(array->mCount);
    }
    return gpUndefinedValue;
}

int AptArray::defaultSortCompareFunc(const void *a, const void *b)
{
    AptValue *first = *(AptValue **)a;
    AptValue *second = *(AptValue **)b;
    EAStringC firstText;
    EAStringC secondText;
    first->toString(firstText);
    second->toString(secondText);
    return strcmp(firstText.c_str(), secondText.c_str());
}

int AptArray::scriptFunctionSortFunc(const void *a, const void *b)
{
    if (!gpfnScriptSortFunctionFunction)
        return 0;
    AptValue *first = *(AptValue **)a;
    AptValue *second = *(AptValue **)b;
    AptActionSetup setup;
    void *base = gAptActionInterpreter.PrepareForExecution(&setup);
    gAptActionInterpreter.stackPush(second);
    gAptActionInterpreter.stackPush(first);
    gAptActionInterpreter.callFunction(gpfnScriptSortFunctionContext, gpfnScriptSortFunctionFunction, 2);
    int result = gAptActionInterpreter.stackAt(0)->toInteger();
    gAptActionInterpreter.stackPop();
    gAptActionInterpreter.CleanupAfterExecution(base, &setup);
    return result;
}

AptValue *AptArray::sMethod_sort(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        if (count == 0) {
            qsort(array->mItems, array->mCount, sizeof(AptValue *), defaultSortCompareFunc);
        } else {
            AptValue *function = gAptActionInterpreter.stackAt(0);
            gpfnScriptSortFunctionFunction = function;
            gpfnScriptSortFunctionContext = ((AptScriptFunctionBase *)function)->mCIH;
            qsort(array->mItems, array->mCount, sizeof(AptValue *), scriptFunctionSortFunc);
        }
    }
    return gpUndefinedValue;
}

int AptArray::defaultSortOnCompareFunc(const void *a, const void *b)
{
    AptValue *first = *(AptValue **)a;
    AptValue *second = *(AptValue **)b;
    if (first->isObject() && second->isObject()) {
        AptObject *firstObject = (AptObject *)first;
        AptObject *secondObject = (AptObject *)second;
        AptValue *firstMember = 0;
        AptValue *secondMember = 0;
        firstMember = firstObject->mHash.Lookup(&strFieldName);
        if (!firstMember)
            return 0;
        secondMember = secondObject->mHash.Lookup(&strFieldName);
        if (!secondMember)
            return 0;
        return defaultSortCompareFunc(&firstMember, &secondMember);
    } else if (first->isArray() && second->isArray()) {
        AptValue *firstItem = 0;
        AptValue *secondItem = 0;
        firstItem = first->c_array()->get(atoi(strFieldName.c_str()));
        secondItem = second->c_array()->get(atoi(strFieldName.c_str()));
        return defaultSortCompareFunc(&firstItem, &secondItem);
    }
    return 0;
}

AptValue *AptArray::sMethod_sortOn(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        if (count > 0) {
            gAptActionInterpreter.stackAt(0)->toString(strFieldName);
            qsort(array->mItems, array->mCount, sizeof(AptValue *), defaultSortOnCompareFunc);
            strFieldName.Clear();
        }
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_reverse(AptValue *self, int count)
{
    if (self->isArray()) {
        // c_array each time, not a local: the game rereads the count at the top of the loop.
        for (int i = 0; i < self->c_array()->mCount / 2; i++) {
            AptValue *value = self->c_array()->mItems[i];
            self->c_array()->mItems[i] = self->c_array()->mItems[self->c_array()->mCount - i - 1];
            self->c_array()->mItems[self->c_array()->mCount - i - 1] = value;
        }
        return self;
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_splice(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        if (count > 0) {
            int start = gAptActionInterpreter.stackAt(0)->toInteger();
            if (start < 0)
                start += array->mCount;
            int removed = array->mCount - start;
            if (count > 1)
                removed = gAptActionInterpreter.stackAt(1)->toInteger();
            if (removed > array->mCount - start)
                removed = array->mCount - start;
            if (start >= array->mCount)
                removed = 0;
            // One counter for the three loops: the game keeps it in s0 throughout.
            int i;
            for (i = 0; i < removed; i++) {
                AptValue *value = array->GetAt(start + i);
                if (value)
                    value->Release(__PRETTY_FUNCTION__, APTARRAY_CPP, 0x375);
            }
            memmove(array->mItems + start, array->mItems + (start + removed),
                    (array->mCount - (start + removed)) * sizeof(AptValue *));
            for (i = 0; i < removed; i++)
                array->mItems[array->mCount - removed + i] = 0;
            array->mCount -= removed;
            if (count > 2) {
                int added = count - 2;
                array->_reserve(array->mCount + added);
                memmove(array->mItems + (start + added), array->mItems + start,
                        (array->mCount - start) * sizeof(AptValue *));
                array->mCount += added;
                for (i = 0; i < added; i++) {
                    array->mItems[start + i] = 0;
                    array->set(start + i, gAptActionInterpreter.stackAt(i + 2));
                }
            }
        } else {
            return gpUndefinedValue;
        }
        return self;
    }
    return gpUndefinedValue;
}

AptValue *AptArray::sMethod_slice(AptValue *self, int count)
{
    if (self->isArray()) {
        AptArray *array = self->c_array();
        int start = 0;
        int end = array->mCount;
        if (count > 0) {
            start = gAptActionInterpreter.stackAt(0)->toInteger();
            if (start < 0)
                start += array->mCount;
        }
        if (count > 1) {
            end = gAptActionInterpreter.stackAt(1)->toInteger();
            if (end < 0)
                end += array->mCount;
            else if (end > array->mCount)
                end = array->mCount;
        }
        if (start > end || start < 0 || end < 0)
            return gpUndefinedValue;
        AptArray *result = new AptArray;
        for (int i = start; i < end; i++)
            result->set(result->mCount, array->GetAt(i));
        return result;
    }
    return gpUndefinedValue;
}

AptValue *AptArray::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? ArrayMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1: // length
            return AptInteger::Create(mCount);
        case 2:
            APT_NATIVE_METHOD(concat, APTARRAY_CPP, 0x19e)
        case 3:
            APT_NATIVE_METHOD(join, APTARRAY_CPP, 0x1a2)
        case 13:
            APT_NATIVE_METHOD(join, APTARRAY_CPP, 0x1a8)
        case 4:
            APT_NATIVE_METHOD(pop, APTARRAY_CPP, 0x1ac)
        case 5:
            APT_NATIVE_METHOD(push, APTARRAY_CPP, 0x1b0)
        case 6:
            APT_NATIVE_METHOD(shift, APTARRAY_CPP, 0x1b4)
        case 7:
            APT_NATIVE_METHOD(unshift, APTARRAY_CPP, 0x1b8)
        case 8:
            APT_NATIVE_METHOD(reverse, APTARRAY_CPP, 0x1bc)
        case 9:
            APT_NATIVE_METHOD(sort, APTARRAY_CPP, 0x1c0)
        case 10:
            APT_NATIVE_METHOD(splice, APTARRAY_CPP, 0x1c4)
        case 11:
            APT_NATIVE_METHOD(slice, APTARRAY_CPP, 0x1c8)
        case 12:
            APT_NATIVE_METHOD(sortOn, APTARRAY_CPP, 0x1cc)
        }
    }
    char *end = 0;
    int index = strtol(name->c_str(), &end, 10);
    int size = name->Size();
    if (size > 0 && end == name->c_str() + size)
        return context->c_array()->get(index);
    return Lookup(name);
}
