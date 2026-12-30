#ifndef GAME_SIMULATOR_CORE_SIMPLERECONOBJECT_H
#define GAME_SIMULATOR_CORE_SIMPLERECONOBJECT_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/ReconBuffer.h"
#include "game/simulator/core2/ReconObject.h"

// Wii: SimpleReconObject<T>, which streams an object of a class that isn't a ReconObject itself.
template <class T>
class SimpleReconObject : public ReconObject {
public:
    T *mObject; // 0x04
    int mType;  // 0x08  the resource type. Names ours

    SimpleReconObject(T *object, int type) : mObject(object), mType(type) {}
    virtual void DoStream(ReconBuffer *buffer, int version);
    virtual u32 GetType();
};

#endif
