#include "common/EASTLVector.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

// The ad cache's vector: its elements hold references, so each copy adds one and each
// overwritten or destroyed element drops one.
template <>
inline ConsoleAutoRefCount<TreeTableAdQuickData>::ConsoleAutoRefCount(const ConsoleAutoRefCount &other)
    : mObject(other.mObject)
{
    if (mObject)
        mObject->AddRef();
}

// The copies that overwrite an element. The class's own copy assignment isn't declared in its
// header, where the default one would do for everyone else, so it is written out here.
struct CountedCopy : eastl::ElementCopy {
    typedef ConsoleAutoRefCount<TreeTableAdQuickData> Ref;

    static void Assign(Ref &to, const Ref &from)
    {
        if (&from != &to)
            to = from.mObject;
    }
    static Ref *Backward(Ref *first, Ref *last, Ref *result)
    {
        while (last != first) {
            --result;
            --last;
            Assign(*result, *last);
        }
        return result;
    }
    static void FillImp(Ref *first, Ref *last, const Ref &value)
    {
        for (; first != last; ++first)
            Assign(*first, value);
    }
    static void Fill(Ref *first, Ref *last, const Ref &value) { FillImp(first, last, value); }
};

VECTOR_INSERT_N(ConsoleAutoRefCount<TreeTableAdQuickData>, InlineAllocate, CountedCopy)
