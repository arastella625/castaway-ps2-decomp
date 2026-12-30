// The game's out-of-line copies of AptValue's small inline members and its two constructors
// (Wii: weak functions in Apt.cpp and AptActionInterpreter.cpp), in the game's order. This file
// must not include _Apt.h, whose inline twins the rest of Apt uses.
#include "AptValue.h"

// The value goes on the release list, so that one nobody keeps goes at the end of the frame;
// objects (0x1C) and script functions (0x2B, 0x2C) don't.
AptValue::AptValue(AptVirtualFunctionTable_Indices type)
{
    setVtblIndex(type);
    setRefCount(0);
    setIsDefined(true);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(true);
    mAllocationNumber = snCurrentAllocationNumber++;
    if (type == 0x1c || type == 0x2b || type == 0x2c) {
        ClearReleaseAtEnd();
    } else {
        SetReleaseAtEnd();
        gpValuesToRelease->PushValue(this);
    }
    SetMaxRefCountHit(false);
}

AptValue::AptValue(AptVirtualFunctionTable_Indices type, CIH_ONLY)
{
    setVtblIndex(type);
    setRefCount(0);
    setIsDefined(true);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(false);
    mAllocationNumber = snCurrentAllocationNumber++;
    SetMaxRefCountHit(false);
    ClearReleaseAtEnd();
}

static inline void setMaxRefCountHit(AptValue *value, bool hit)
{
    value->mMaxRefCountHit = hit ? 1 : 0;
}

void AptValue::SetMaxRefCountHit(bool hit)
{
    mMaxRefCountHit = hit ? 1 : 0;
}

unsigned int AptValue::getVtblIndex() const
{
    return mVtblIndex;
}

void AptValue::setRefCount(unsigned int count)
{
    if (count > 0xfff) {
        setMaxRefCountHit(this, true); // SetMaxRefCountHit inlined
        count = 0xfff;
    }
    mRefCount = count;
}

void AptValue::setVtblIndex(AptVirtualFunctionTable_Indices type)
{
    mVtblIndex = type;
}

void AptValue::setIsDefined(bool defined)
{
    mIsDefined = defined ? 1 : 0;
}

void AptValue::setGCMark(bool mark)
{
    mGCMark = mark ? 1 : 0;
}

void AptValue::setGCRoot(unsigned int root)
{
    mGCRoot = root;
}

void AptValue::SetReleaseAtEnd()
{
    mReleaseAtEnd = 1;
}

void AptValue::ClearReleaseAtEnd()
{
    mReleaseAtEnd = 0;
}

int AptValue::isUndefined() const
{
    bool defined = mIsDefined;
    return !defined;
}

void AptValueVector::PushValue(AptValue *value)
{
    if (mCount >= mCapacity) {
        value->mReleaseAtEnd = 0;
        return;
    }
    mValues[mCount++] = value;
}
