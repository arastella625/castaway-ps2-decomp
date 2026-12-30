#ifndef _APT_H
#define _APT_H

#include "AptNativeHash.h"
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

inline void AptValue::setVtblIndex(AptVirtualFunctionTable_Indices type)
{
    mVtblIndex = type;
}

inline void AptValue::SetMaxRefCountHit(bool hit)
{
    mMaxRefCountHit = hit ? 1 : 0;
}

inline void AptValue::setRefCount(unsigned int count)
{
    if (count > 0xfff) {
        SetMaxRefCountHit(true);
        count = 0xfff;
    }
    mRefCount = count;
}

inline void AptValue::setIsDefined(bool defined)
{
    mIsDefined = defined ? 1 : 0;
}

inline void AptValue::setGCMark(bool mark)
{
    mGCMark = mark ? 1 : 0;
}

inline void AptValue::setGCRoot(unsigned int root)
{
    mGCRoot = root;
}

inline void AptValue::SetReleaseAtEnd()
{
    mReleaseAtEnd = 1;
}

inline void AptValue::ClearReleaseAtEnd()
{
    mReleaseAtEnd = 0;
}

inline void AptValueVector::PushValue(AptValue *value)
{
    if (mCount >= mCapacity) {
        value->ClearReleaseAtEnd();
        return;
    }
    mValues[mCount++] = value;
}

inline bool AptValue::getIsDefined() const
{
    return mIsDefined;
}

// Through the bool, as on the Wii: the game reads the bit with sra 4, andi 1 and then flips it
// with xori 1. Reading the field straight (!mIsDefined) flips before masking
// (AptDisplayList::removeObject).
inline int AptValue::isUndefined() const
{
    return !getIsDefined();
}

// Types 0xC to 0x13 are the character instances.
inline int AptValue::isCIH(bool evenIfUndefined) const
{
    int result = 0;
    unsigned int type = getVtblIndex();
    if (type >= 0xc && type <= 0x13 && (evenIfUndefined || !isUndefined()))
        result = 1;
    return result;
}

inline AptCIH *AptValue::c_cih(bool evenIfUndefined) const
{
    return (AptCIH *)this;
}

// A string (1) or a String object (0x2A).
inline int AptValue::isString() const
{
    int result = 0;
    unsigned int type = getVtblIndex();
    if ((type == 1 || type == 0x2a) && !isUndefined())
        result = 1;
    return result;
}

// A defined integer (7).
inline int AptValue::isInteger() const
{
    int result = 0;
    if (getVtblIndex() == 7 && !isUndefined())
        result = 1;
    return result;
}

// A defined float (6).
inline int AptValue::isFloat() const
{
    int result = 0;
    if (getVtblIndex() == 6 && !isUndefined())
        result = 1;
    return result;
}

// A defined script function (0x2B to 0x2D).
inline int AptValue::isScriptFunction() const
{
    int result = 0;
    unsigned int type = getVtblIndex();
    if (type >= 0x2b && type <= 0x2d && !isUndefined())
        result = 1;
    return result;
}

// A defined native function (9).
inline int AptValue::isNativeFunction() const
{
    int result = 0;
    if (getVtblIndex() == 9 && !isUndefined())
        result = 1;
    return result;
}

// A defined extern object (0xB), whose members the game answers.
inline int AptValue::isExtern() const
{
    int result = 0;
    if (getVtblIndex() == 0xb && !isUndefined())
        result = 1;
    return result;
}

// A defined Object (0x1B).
inline int AptValue::isObject() const
{
    int result = 0;
    if (getVtblIndex() == 0x1b && !isUndefined())
        result = 1;
    return result;
}

// A defined boolean (5).
inline int AptValue::isPrototype() const
{
    int result = 0;
    if (getVtblIndex() == 0x1c && !isUndefined())
        result = 1;
    return result;
}

inline int AptValue::isBoolean() const
{
    int result = 0;
    if (getVtblIndex() == 5 && !isUndefined())
        result = 1;
    return result;
}

// A defined register operand (4), which a push action replaces with the register's value.
inline int AptValue::isRegister() const
{
    int result = 0;
    if (getVtblIndex() == 4 && !isUndefined())
        result = 1;
    return result;
}

// A defined dictionary operand (8), which a push action replaces with the constant.
inline int AptValue::isLookup() const
{
    int result = 0;
    if (getVtblIndex() == 8 && !isUndefined())
        result = 1;
    return result;
}

// null (3).
inline int AptValue::isNone() const { return getVtblIndex() == 3; }

// A defined array (0x16).
inline int AptValue::isArray() const
{
    int result = 0;
    if (getVtblIndex() == 0x16 && !isUndefined())
        result = 1;
    return result;
}

// AptNativeHash.h's, here because they call AptValue's virtuals.
inline void AptNativeHash::Set__Proto__(AptValue *value)
{
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x50);
    if (mProto)
        mProto->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x51);
    mProto = value;
}

inline void AptNativeHash::SetPrototype(AptValue *value)
{
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x66);
    if (mPrototype)
        mPrototype->Release(__PRETTY_FUNCTION__, APTNATIVEHASH_H_FILE, 0x67);
    mPrototype = value;
}

// The XML values: a node (0x20), a document (0x21) and a node's attributes (0x22).
inline int AptValue::isXmlNode() const
{
    bool result = getVtblIndex() == 0x20;
    return result;
}
inline int AptValue::isXml() const
{
    bool result = getVtblIndex() == 0x21;
    return result;
}
inline int AptValue::isXmlAttributes() const
{
    bool result = getVtblIndex() == 0x22;
    return result;
}
inline AptXmlNode *AptValue::c_xmlnode() const { return (AptXmlNode *)this; }
inline AptXml *AptValue::c_xml() const { return (AptXml *)this; }
inline AptXmlAttributes *AptValue::c_xmlattributes() const { return (AptXmlAttributes *)this; }

#endif
