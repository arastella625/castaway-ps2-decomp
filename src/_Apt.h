#ifndef _APT_H
#define _APT_H

#include "AptValue.h"

// Inline bodies of AptValue's accessors, kept apart from the class as in Apt's own _Apt.h
// (the file AptArray's SetAt names). A .cpp includes this after the class headers, so the
// in-class inlines compiled before it, such as AptCIH::isLevelInst, call the out-of-line
// copies at 0x3ACD28 and 0x3ACE70 as the game does, while the .cpp's own functions inline
// them (AptValue::CanCreateScriptObject).

inline unsigned int AptValue::getVtblIndex() const
{
    return mVtblIndex;
}

inline int AptValue::isUndefined() const
{
    return !mIsDefined;
}

#endif
