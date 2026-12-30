// The script's TextFormat object reads its members here (Wii: AptTextFormat.cpp), in a file of
// its own because the rebuild takes only one switch table per object.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "_Apt.h"
#include "AptString.h"
#include "AptTextFormat.h"

AptTextFormat::~AptTextFormat() {}

#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptBoolean.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "StringPool.h"

AptValue *AptTextFormat::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member =
        context ? TextFormatMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1: { // align
            AptString *text = AptString::Create();
            switch (mAlign) {
            case 0:
                text->cpy(StringPool::GetString(0x56));
                break;
            case 1:
                text->cpy(StringPool::GetString(0x7e));
                break;
            case 2:
                text->cpy(StringPool::GetString(0x29));
                break;
            case 3:
                return gpUndefinedValue;
            default:
                return gpUndefinedValue;
            }
            return text;
        }
        case 3: // bold
            if (!(mStyle & 0x10000))
                return gpUndefinedValue;
            return AptBoolean::Create((mStyle & 1) == 1);
        case 5: // color
            if (mColour == -1)
                return gpUndefinedValue;
            return AptInteger::Create(mColour & 0xFFFFFF);
        case 6: { // font
            if (mFont.IsEmpty())
                return gpUndefinedValue;
            AptString *text = AptString::Create();
            text->cpy(mFont.c_str());
            return text;
        }
        case 7:
            if (field_0x14 == -1)
                return gpUndefinedValue;
            return AptInteger::Create(field_0x14);
        case 8: { // italic
            if (!(mStyle & 0x100000))
                return gpUndefinedValue;
            unsigned int italic = mStyle & 0x10;
            return AptBoolean::Create(italic != 0);
        }
        case 10:
            if (field_0x18 == -1)
                return gpUndefinedValue;
            return AptInteger::Create(field_0x18);
        case 11:
            if (field_0x1C == -1)
                return gpUndefinedValue;
            return AptInteger::Create(field_0x1C);
        case 14: // size
            if (mSize == -1.0f)
                return gpUndefinedValue;
            return AptFloat::Create(mSize);
        case 15: { // underline
            if (!(mStyle & 0x1000000))
                return gpUndefinedValue;
            unsigned int underline = mStyle & 0x100;
            return AptBoolean::Create(underline != 0);
        }
        }
    }
    return 0;
}
