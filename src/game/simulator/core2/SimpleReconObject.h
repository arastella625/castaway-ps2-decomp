#ifndef GAME_SIMULATOR_CORE2_SIMPLERECONOBJECT_H
#define GAME_SIMULATOR_CORE2_SIMPLERECONOBJECT_H

#pragma interface

#include "game/simulator/core2/ReconObject.h"

// Wii: SimpleReconObject<T>, which lets an object that isn't a ReconObject be streamed as one.
template <class T> class SimpleReconObject : public ReconObject {
public:
    T *mObject;  // 0x4  names ours
    int mType;   // 0x8

    SimpleReconObject(T *object, int type)
    {
        mObject = object;
        mType = type;
    }
    virtual void DoStream(ReconBuffer *buffer, int version) { mObject->DoStream(buffer, version); }
    virtual u32 GetType() { return mType; }
};

#endif
