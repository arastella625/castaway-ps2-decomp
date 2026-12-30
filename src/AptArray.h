#ifndef APTARRAY_H
#define APTARRAY_H

#pragma interface

#include "AptObject.h"

// Wii: AptArray (AptArray.cpp), a script array. 48 bytes: the element pointers live in a
// buffer from the non-GC pool. Its destructor shows only AptObject's
// vtable, from the inlined ~AptObject: the store of its own before that is dead.
class AptArray : public AptObject {
public:
    AptValue **mItems; // 0x24
    int mCapacity;     // 0x28: a power of two, at least 8
    int mCount;        // 0x2C

    AptArray(); // 0x37F0D8

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptArray(); // 0x37F150

    int length() { return mCount; }
    AptValue *GetAt(int index) const { return mItems[index]; }
    // Inline in _Apt.h (the game keeps that file name in its AddRef and Release arguments).
    void SetAt(int index, AptValue *value)
    {
        AptValue *old = mItems[index];
        value->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "_Apt.h", 0x11c);
        if (old)
            old->Release(__PRETTY_FUNCTION__, APT_SOURCE_DIR "_Apt.h", 0x11d);
        mItems[index] = value;
    }

    static void CleanNativeFunctions();
    void _reserve(int count);
    void set(int index, AptValue *value);
    AptValue *get(int index);
    void toString(EAStringC &out, const char *separator);

    // The script methods, made once and shared by every array.
    static AptValue *psMethod_concat;  // 0x49E3C0
    static AptValue *psMethod_join;    // 0x49E3C4
    static AptValue *psMethod_pop;     // 0x49E3C8
    static AptValue *psMethod_push;    // 0x49E3CC
    static AptValue *psMethod_shift;   // 0x49E3D0
    static AptValue *psMethod_unshift; // 0x49E3D4
    static AptValue *psMethod_sort;    // 0x49E3E0
    static AptValue *psMethod_sortOn;  // 0x49E3E4
    static AptValue *psMethod_reverse; // 0x49E3E8
    static AptValue *psMethod_splice;  // 0x49E3EC
    static AptValue *psMethod_slice;   // 0x49E3F0

    static AptValue *sMethod_concat(AptValue *self, int count);  // 0x3804E0
    static AptValue *sMethod_join(AptValue *self, int count);    // 0x380690
    static AptValue *sMethod_pop(AptValue *self, int count);     // 0x3808A0
    static AptValue *sMethod_push(AptValue *self, int count);    // 0x380928
    static AptValue *sMethod_shift(AptValue *self, int count);   // 0x380A88
    static AptValue *sMethod_unshift(AptValue *self, int count); // 0x380B30
    static AptValue *sMethod_sort(AptValue *self, int count);    // 0x380F40
    static AptValue *sMethod_sortOn(AptValue *self, int count);  // 0x381150
    static AptValue *sMethod_reverse(AptValue *self, int count); // 0x381230
    static AptValue *sMethod_splice(AptValue *self, int count);  // 0x3812E8
    static AptValue *sMethod_slice(AptValue *self, int count);   // 0x381568

    // qsort's comparisons: as text, by a script function, and by the member named in
    // strFieldName. An empty element counts as undefined on Wii; the PS2 build has no test.
    static int defaultSortCompareFunc(const void *a, const void *b);   // 0x380CD8
    static int scriptFunctionSortFunc(const void *a, const void *b);   // 0x380DA0
    static int defaultSortOnCompareFunc(const void *a, const void *b); // 0x380FF0
};

// Does a member name look like an array index: a non-zero number, or starting with '0'?
int _isIndex(const char *name);

#endif
