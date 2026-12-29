#ifndef APTTEXTFORMAT_H
#define APTTEXTFORMAT_H

#pragma interface

#include "AptObject.h"
#include "EAStringC.h"

// Wii: TextFormat, how a text field draws its text; 0x20 bytes. Each member has a value that
// means "leave it as it is", which is what a new one starts with.
class TextFormat {
public:
    EAStringC mFont;       // 0x00: "" for none
    float mSize;           // 0x04: -1 for none
    int mColour;           // 0x08: -1 for none
    int mAlign;            // 0x0C: 0 left, 1 right, 2 center, 3 none
    // Bits 0, 4 and 8: bold, italic and underline. Bits 16, 20 and 24: whether each is given.
    // 2 for none.
    unsigned int mStyle;   // 0x10
    int field_0x14;        // 0x14: the indent, from _createObject; -1 for none
    int field_0x18;        // 0x18: the left margin; -1 for none
    int field_0x1C;        // 0x1C: the right margin; -1 for none

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }

    TextFormat(AptValue *font, float size, unsigned int colour, int bold, int italic, int underline, int url,
               int target, AptValue *align, int leftMargin, int rightMargin, int indent, int leading)
    {
        mSize = size;
        mColour = colour;
        mStyle = 2;
        if (bold == 0)
            mStyle |= 0x10000;
        if (bold == 1)
            mStyle |= 0x10001;
        if (italic == 0)
            mStyle |= 0x100000;
        if (italic == 1)
            mStyle |= 0x100010;
        if (underline == 0)
            mStyle |= 0x1000000;
        if (underline == 1)
            mStyle |= 0x1000100;
        field_0x14 = indent;
        field_0x18 = leftMargin;
        field_0x1C = rightMargin;
        if (!font->isUndefined())
            font->toString(mFont);
        if (!align->isUndefined()) {
            EAStringC name;
            align->toString(name);
            // getTextFormat passes the boolean true for left.
            if (name == "left" || name == "true")
                mAlign = 0;
            else if (name == "center")
                mAlign = 2;
            else if (name == "right")
                mAlign = 1;
            else
                mAlign = 3;
        } else {
            mAlign = 3;
        }
    }
    TextFormat(const TextFormat *other) : mFont("")
    {
        mSize = -1.0f;
        mColour = -1;
        mAlign = 3;
        mStyle = 2;
        field_0x14 = -1;
        field_0x18 = -1;
        field_0x1C = -1;
        copyTextFormatObj(other);
    }
    // Takes over the members the other one gives.
    void copyTextFormatObj(const TextFormat *other); // 0x389938, inlined in most places
};

#ifndef TEXTFORMAT_OUT_OF_LINE
inline
#endif
void TextFormat::copyTextFormatObj(const TextFormat *other)
{
    if (other->mAlign != 3)
        mAlign = other->mAlign;
    if (other->mColour != -1)
        mColour = other->mColour;
    if (other->mFont != "")
        mFont = other->mFont;
    if (other->mSize != -1.0f)
        mSize = other->mSize;
    if (other->mStyle != 2)
        mStyle = other->mStyle;
    if (other->field_0x14 != -1)
        field_0x14 = other->field_0x14;
    if (other->field_0x18 != -1)
        field_0x18 = other->field_0x18;
    if (other->field_0x1C != -1)
        field_0x1C = other->field_0x1C;
}

// Wii: AptTextFormat (type 0x24), the script's TextFormat object; 0x44 bytes.
class AptTextFormat : public AptObject, public TextFormat { // TextFormat at 0x24
public:
    static void *operator new(unsigned int size) { return AptObject::operator new(size); }
    static void operator delete(void *block, unsigned int size) { AptObject::operator delete(block, size); }

    AptTextFormat(AptValue *font, float size, unsigned int colour, int bold, int italic, int underline, int url,
                  int target, AptValue *align, int leftMargin, int rightMargin, int indent, int leading)
        : AptObject((AptVirtualFunctionTable_Indices)0x24, 8),
          TextFormat(font, size, colour, bold, italic, underline, url, target, align, leftMargin, rightMargin,
                     indent, leading)
    {
    }
    AptTextFormat(const TextFormat *other) : AptObject((AptVirtualFunctionTable_Indices)0x24, 8), TextFormat(other)
    {
        copyTextFormatObj(other);
    }
    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;       // 0x3A7988
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value); // 0x3A7FC8
    virtual ~AptTextFormat();
};

#endif
