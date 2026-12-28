// The caches and the map are copied by constructors of their own here.
#define EASTL_COPY_CONSTRUCTORS
#include "game/simulator/core/Behavior.h"

template <class T>
inline ConsoleAutoRefCount<T>::ConsoleAutoRefCount(const ConsoleAutoRefCount<T> &other)
    : mObject(other.mObject)
{
    if (mObject)
        mObject->AddRef();
}

#include "game/simulator/objectdata/XObjLang.h"

// The compiler's own in the game: member by member, with a reference for each cached resource.
NamespaceSelector::NamespaceSelector(const NamespaceSelector &other)
    : mID(other.mID), field_0x4(other.field_0x4), mStringSets(other.mStringSets),
      mConstants(other.mConstants), mSounds(other.mSounds), field_0x2c(other.field_0x2c),
      mTreeSet(other.mTreeSet)
{
}
