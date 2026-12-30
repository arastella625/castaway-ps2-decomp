#include "game/AptFormat.h"
#include "engine/core/EClockMan.h"

AptFormat::AptFormat(AptWord *word)
    : mHasSize(false), field_0x4(false), field_0x8(false), mEndsSize(false), field_0x10(0),
      field_0x14(false), field_0x18(false), field_0x1c(false), field_0x20(true), mSize(12.0f),
      field_0x28(0.0f), field_0x34(0.0f), mExtra(0), field_0x58(0.0f), mWord(word)
{
    mColour = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    field_0x30 = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    field_0x38 = EVec2(0.0f, 0.0f);
    field_0x40 = new EVec4;
    mStartTime = _pClockMan->GetSec(&_sysclock);
    field_0x4c = EVec3(1.0f, 0.0f, 0.0f);
    field_0x5c = EVec3(0.0f);
}

AptFormat::~AptFormat()
{
    delete field_0x40;
    delete field_0x30;
    delete mColour;
    if (mExtra) {
        delete mExtra;
        mExtra = 0;
    }
}

void AptFormat::CopyForward(AptFormat *from)
{
    mHasSize = from->mHasSize;
    field_0x4 = from->field_0x4;
    field_0x8 = from->field_0x8;
    mEndsSize = from->mEndsSize;
    field_0x10 = from->field_0x10;
    field_0x14 = from->field_0x14;
    field_0x18 = from->field_0x18;
    field_0x1c = from->field_0x1c;
    mSize = from->mSize;
    field_0x28 = from->field_0x28;
    *mColour = *from->mColour;
    *field_0x30 = *from->field_0x30;
    field_0x34 = from->field_0x34;
    field_0x38 = from->field_0x38;
    *field_0x40 = *from->field_0x40;
    if (from->mExtra) {
        if (!mExtra)
            mExtra = new AptFormatExtra;
        *mExtra = *from->mExtra;
    }
    mStartTime = from->mStartTime;
    field_0x4c = from->field_0x4c;
    field_0x58 = from->field_0x58;
    field_0x5c = from->field_0x5c;
}
