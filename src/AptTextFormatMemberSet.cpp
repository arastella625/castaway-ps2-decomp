// The script's TextFormat object takes its members here (Wii: AptTextFormat.cpp), in a file of
// its own because the rebuild takes only one switch table per object.
#include "AptTextFormat.h"
#include "AptMembersIndex.h"
#include "_Apt.h"

int AptTextFormat::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    const AptMemberName *member =
        context ? TextFormatMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1: { // align
            EAStringC text;
            value->toString(text);
            if (text == "left" || text == "true")
                mAlign = 0;
            else if (text == "center")
                mAlign = 2;
            else if (text == "right")
                mAlign = 1;
            else if (text == "false" || text == "none")
                mAlign = 3;
            return 1;
        }
        case 5: // color
            mColour = value->toInteger() & 0xFFFFFF;
            return 1;
        case 6: // font
            value->toString(mFont);
            return 1;
        case 2:
            return 1;
        case 3: { // bold
            EAStringC text;
            value->toString(text);
            if (text == "true")
                mStyle |= 0x10001;
            if (text == "false") {
                mStyle |= 0x10000;
                if (mStyle & 1)
                    mStyle ^= 1;
            }
            return 1;
        }
        case 4:
            return 1;
        case 7:
            field_0x14 = value->toInteger();
            return 1;
        case 8: { // italic
            EAStringC text;
            value->toString(text);
            if (text == "true") {
                mStyle |= 0x100010;
            } else if (text == "false") {
                mStyle |= 0x100000;
                if (mStyle & 0x10)
                    mStyle ^= 0x10;
            } else {
                mStyle |= 0x10;
                mStyle ^= 0x10;
            }
            return 1;
        }
        case 9:
            return 1;
        case 10:
            field_0x18 = value->toInteger();
            return 1;
        case 11:
            field_0x1C = value->toInteger();
            return 1;
        case 12:
        case 13:
        case 16:
            return 1;
        case 15: { // underline
            EAStringC text;
            value->toString(text);
            if (text == "true") {
                mStyle |= 0x1000100;
            } else if (text == "false") {
                mStyle |= 0x1000000;
                if (mStyle & 0x100)
                    mStyle ^= 0x100;
            } else {
                mStyle |= 0x1000000;
                mStyle ^= 0x100;
            }
            return 1;
        }
        case 14: // size
            mSize = value->toFloat();
            return 1;
        }
    }
    return 0;
}
