// The game's out-of-line copies of EAStringC's inline members (Wii: weak functions in Apt.cpp),
// in the game's order. The rest of Apt gets the inline bodies from the header.
#define EASTRINGC_OUT_OF_LINE
#include "EAStringC.h"

int EAStringC::IsEmpty() const
{
    return mData == &s_EmptyInternalData;
}

EAStringC::EAStringC()
{
    mData = &s_EmptyInternalData;
    s_EmptyInternalData.mRefCount++;
}

EAStringC::EAStringC(const char *text)
{
    InitFromBuffer(text);
}

EAStringC::EAStringC(const EAStringC &other)
{
    mData = other.mData;
    mData->mRefCount++;
}

EAStringC::~EAStringC()
{
    DecreaseInternalRefCount(mData);
}

EAStringC &EAStringC::operator=(const EAStringC &other)
{
    other.mData->mRefCount++;
    DecreaseInternalRefCount(mData);
    mData = other.mData;
    return *this;
}

// As on the Wii: the lengths, then the buffers, then memcmp over the length.
int EAStringC::operator==(const EAStringC &other) const
{
    unsigned int len = mData->mSize;
    if (len != other.mData->mSize)
        return 0;
    if (mData == other.mData)
        return 1;
    return memcmp(mData->mText, other.mData->mText, len) == 0;
}

int EAStringC::operator==(const char *text) const
{
    return strcmp(GetBuffer(), text) == 0;
}

int EAStringC::operator!=(const char *text) const
{
    return strcmp(GetBuffer(), text) != 0;
}

void EAStringC::Clear()
{
    DecreaseInternalRefCount(mData);
    mData = &s_EmptyInternalData;
    s_EmptyInternalData.mRefCount++;
}

const char *EAStringC::GetCString() const
{
    return mData->mText;
}

const char *EAStringC::ToCString() const
{
    return mData->mText;
}
